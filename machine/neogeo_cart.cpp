// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The cartridges with more than ROM on them: Garou's, with SNK's CMC42 (its sprites and fix tiles encrypted) and the
// SMA chip (its program scrambled, its own banking and a random number generator); KOF '98's, its program scrambled and
// an ALTERA chip (EPM7128S) beside 242-P1 that lays other words over 000100-000103 when told to; and Matrimelee's, with
// the CMC50 (sprites, fix tiles and the Z80's program encrypted), the NEO-PCM2 (its samples scrambled) and its
// program's banks out of order; KOF 2003's, the same two chips with the NEO-PVC (its program scrambled, 8 KB of RAM, its own
// banking and a colour converter); and KOF 2002's, Samurai Shodown V's and its Special's, the same chips with their own keys. Plain cartridges (KOF '97, The Last
// Blade 2, Waku Waku 7, Breakers Revenge) have nothing here.
//
// Garou's and Matrimelee's ported from vornoff's Neo Geo Launcher (MIT, https://github.com/vornoff/neogeo-launcher,
// src/cart_prot.c), itself a port of MAME's src/devices/bus/neogeo/prot_cmc.cpp, prot_sma.cpp, prot_pcm2.cpp and
// prot_kof2k2.cpp (KOF 2002's, Samurai Shodown V's and its Special's from MAME's kof2k2.cpp); KOF 2003's program from MAME's
// prot_pvc.cpp, its XORs not there but found from the program itself (PvcUnmask); KOF '98's from MAME's src/devices/bus/neogeo/prot_kof98.cpp
// (all BSD-3-Clause; copyright-holders: S. Smith, David Haywood, Fabio Priuli, iq_132). Algorithms only: the
// decryption is done at load from the player's own set. The games' sprite keys are not here: each is found at
// load from the set's own sprites (CmcSolveKey), as Samurai Shodown V Special's sample values are (Pcm2Solve); the Z80 program's key is the sum of its ROM's first 64 KB.
//
// BrezzaSoft's (V-Liner, Jockey Grand Prix): 8 KB of battery-backed RAM at 200000 and input ports at 280000 and 2C0000, as
// the two games' own programs use them; the MiSTer core has neither.
//
// The MiSTer core (the reference this port is held to) decrypts nothing itself: its loader takes sets already decrypted
// (the same data these algorithms make from MAME's set), and the core has only the run-time parts: the SMA, the
// NEO-PVC (rtl/io/neo_pvc.v, whose rules the port's follow), and
// NEO-CMC's fix-layer banking (rtl/video/neo_cmc.v; romsets.xml's cmc: Garou 1, a bank for each line; Matrimelee 2, for
// each six columns; KOF 2002 and Samurai Shodown V Special none: not banked), which the video does as video.fixBankType (machine/neogeo_video.cpp).
// It has no KOF '98 overlay.
#include "neogeo.h"
#include "neogeo_bootleg.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <vector>

#include <zlib.h>

namespace neogecomp {

namespace {
#include "../third_party/neogeo-launcher/cart_prot_tables.inc"

    // MAME's bitswap: the bits named from the result's highest to its lowest
    uint32_t Bitswap(uint32_t v, std::initializer_list<int> bits) {
        uint32_t r = 0;
        int n = static_cast<int>(bits.size());
        for (int b : bits) {
            r |= ((v >> b) & 1u) << --n;
        }
        return r;
    }

    // ---- CMC42 ----
    struct CmcTables {
        const uint8_t *type0_t03, *type0_t12, *type1_t03, *type1_t12, *xor8_15a, *xor8_15b, *xor16_23a, *xor16_23b, *xor0_7;
    };
    const CmcTables kCmc42{kof99_type0_t03, kof99_type0_t12, kof99_type1_t03, kof99_type1_t12, kof99_address_8_15_xor1,
                           kof99_address_8_15_xor2, kof99_address_16_23_xor1, kof99_address_16_23_xor2, kof99_address_0_7_xor};
    const CmcTables kCmc50{kof2000_type0_t03, kof2000_type0_t12, kof2000_type1_t03, kof2000_type1_t12, kof2000_address_8_15_xor1,
                           kof2000_address_8_15_xor2, kof2000_address_16_23_xor1, kof2000_address_16_23_xor2, kof2000_address_0_7_xor};

    void CmcDecrypt(const CmcTables &t, uint8_t &r0, uint8_t &r1, uint8_t c0, uint8_t c1, const uint8_t *hi, const uint8_t *lo,
                    const uint8_t *table1, int base, int invert) {
        const uint8_t tmp = table1[(base & 0xFF) ^ t.xor0_7[(base >> 8) & 0xFF]];
        const uint8_t xor0 = static_cast<uint8_t>((hi[(base >> 8) & 0xFF] & 0xFE) | (tmp & 0x01));
        const uint8_t xor1 = static_cast<uint8_t>((tmp & 0xFE) | (lo[(base >> 8) & 0xFF] & 0x01));
        if (invert) {
            r0 = c1 ^ xor0;
            r1 = c0 ^ xor1;
        } else {
            r0 = c0 ^ xor0;
            r1 = c1 ^ xor1;
        }
    }

    // The first step, the same for every game of the chip: each 4-byte word decrypted where it is, by its address
    void CmcDecryptWord(const CmcTables &t, const uint8_t *in, uint8_t *out, int p) {
        CmcDecrypt(t, out[0], out[3], in[0], in[3], t.type0_t03, t.type0_t12, t.type1_t03, p, (p >> 8) & 1);
        CmcDecrypt(t, out[1], out[2], in[1], in[2], t.type0_t12, t.type0_t03, t.type1_t12, p, ((p >> 16) ^ t.xor16_23b[(p >> 8) & 0xFF]) & 1);
    }

    // The second: where word p's bytes come from, moved by the game's own byte (`extraXor`, the sprite key)
    int CmcWordFrom(const CmcTables &t, int p, int extraXor, size_t size) {
        const int words = static_cast<int>(size / 4);
        int base = p ^ extraXor;
        base ^= t.xor8_15a[(base >> 16) & 0xFF] << 8;
        base ^= t.xor8_15b[base & 0xFF] << 8;
        base ^= t.xor16_23a[base & 0xFF] << 16;
        base ^= t.xor16_23b[(base >> 8) & 0xFF] << 16;
        base ^= t.xor0_7[(base >> 8) & 0xFF];
        if (size == 0x3000000) {
            return p < 0x2000000 / 4 ? (base & (0x2000000 / 4 - 1)) : 0x2000000 / 4 + (base & (0x1000000 / 4 - 1));
        }
        if (size == 0x6000000) {
            return p < 0x4000000 / 4 ? (base & (0x4000000 / 4 - 1)) : 0x4000000 / 4 + (base & (0x1000000 / 4 - 1));
        }
        return base & (words - 1);
    }

    void CmcGfxDecrypt(const CmcTables &t, std::vector<uint8_t> &rom, int extraXor) {
        const int words = static_cast<int>(rom.size() / 4);
        std::vector<uint8_t> buf(rom.size());
        for (int p = 0; p < words; p++) {
            CmcDecryptWord(t, &rom[4 * static_cast<size_t>(p)], &buf[4 * static_cast<size_t>(p)], p);
        }
        for (int p = 0; p < words; p++) {
            std::memcpy(&rom[4 * static_cast<size_t>(p)], &buf[4 * static_cast<size_t>(CmcWordFrom(t, p, extraXor, rom.size()))], 4);
        }
    }

    // The game's sprite key, found from the player's own set at load and never stored: each of the 256 values a key can
    // have is tried on a small slice of the sprites (4 KB from 64 KB before their end, among the fix tiles cut from
    // there), decrypted alone, and the one whose slice has the CRC-32 game.cfg gives (`sprite_check`: a checksum of
    // decrypted tiles, as the set's files have theirs, not the key) is the key. Exactly one must: none, or more than
    // one, is a set this is not. -1 when none is found
    constexpr size_t kCheckFromEnd = 0x10000, kCheckSize = 0x1000;
    int CmcSolveKey(const CmcTables &t, const std::vector<uint8_t> &rom, uint32_t check, size_t fromEnd = kCheckFromEnd) {
        if (rom.size() < fromEnd || fromEnd < kCheckSize || rom.size() % 4 || fromEnd % 4) {
            return -1;
        }
        const int from = static_cast<int>((rom.size() - fromEnd) / 4), count = static_cast<int>(kCheckSize / 4);
        std::vector<uint8_t> slice(kCheckSize);
        int found = -1;
        for (int key = 0; key < 256; key++) {
            for (int w = 0; w < count; w++) {
                const size_t at = static_cast<size_t>(CmcWordFrom(t, from + w, key, rom.size()));
                CmcDecryptWord(t, &rom[4 * at], &slice[4 * static_cast<size_t>(w)], static_cast<int>(at));
            }
            if (static_cast<uint32_t>(crc32(0, slice.data(), static_cast<uInt>(slice.size()))) == check) {
                if (found >= 0) {
                    return -1;
                }
                found = key;
            }
        }
        return found;
    }

    // The fix layer's tiles, at the end of the (decrypted) sprite ROM
    void CmcFixFromSprites(const std::vector<uint8_t> &rom, std::vector<uint8_t> &fix, uint32_t size) {
        fix.assign(size, 0);
        const uint8_t *src = rom.data() + rom.size() - size;
        for (uint32_t i = 0; i < size; i++) {
            fix[i] = src[(i & ~0x1Fu) + ((i & 7) << 2) + ((~i & 8) >> 2) + ((i & 0x10) >> 4)];
        }
    }

    // ---- CMC50's Z80 program ----
    // Each 64 KB block's addresses scrambled with a key: the sum of the first 64 KB's bytes as they are in the ROM
    int M1AddressScramble(int address, uint16_t key) {
        static constexpr int kP1[8][16] = {
            {15, 14, 10, 7, 1, 2, 3, 8, 0, 12, 11, 13, 6, 9, 5, 4}, {7, 1, 8, 11, 15, 9, 2, 3, 5, 13, 4, 14, 10, 0, 6, 12},
            {8, 6, 14, 3, 10, 7, 15, 1, 4, 0, 2, 5, 13, 11, 12, 9}, {2, 8, 15, 9, 3, 4, 11, 7, 13, 6, 0, 10, 1, 12, 14, 5},
            {1, 13, 6, 15, 14, 3, 8, 10, 9, 4, 7, 12, 5, 2, 0, 11}, {11, 15, 3, 4, 7, 0, 9, 2, 6, 14, 12, 1, 8, 5, 10, 13},
            {10, 5, 13, 8, 6, 15, 1, 14, 11, 9, 3, 0, 12, 7, 4, 2}, {9, 3, 7, 0, 2, 12, 4, 11, 14, 10, 5, 8, 15, 13, 1, 6},
        };
        const int block = (address >> 16) & 7;
        uint32_t aux = static_cast<uint32_t>(address & 0xFFFF);
        aux ^= Bitswap(key, {12, 0, 2, 4, 8, 15, 7, 13, 10, 1, 3, 6, 11, 9, 14, 5});
        const int *q = kP1[block];
        aux = Bitswap(aux, {q[15], q[14], q[13], q[12], q[11], q[10], q[9], q[8], q[7], q[6], q[5], q[4], q[3], q[2], q[1], q[0]});
        aux ^= m1_address_0_7_xor[(aux >> 8) & 0xFF];
        aux ^= static_cast<uint32_t>(m1_address_8_15_xor[aux & 0xFF]) << 8;
        aux = Bitswap(aux, {7, 15, 14, 6, 5, 13, 12, 4, 11, 3, 10, 2, 9, 1, 8, 0});
        return block << 16 | static_cast<int>(aux);
    }
    // (MAME decrypts into 512 KB, the ROM's own 128 KB followed by nothing; as the address scramble keeps each 64 KB
    // block in itself, the first 128 KB come from the ROM alone, and only they are kept: past them the Z80's banks see the
    // ROM again, as a 128 KB chip on the board would be seen. The core is given what its loader is given, the decrypted
    // ROM of the ROM's size)
    void Cmc50M1Decrypt(std::vector<uint8_t> &m1) {
        const size_t size = m1.size();
        std::vector<uint8_t> rom(std::max<size_t>(size, 0x80000), 0);
        std::memcpy(rom.data(), m1.data(), size);
        uint16_t key = 0;
        for (int i = 0; i < 0x10000; i++) {
            key = static_cast<uint16_t>(key + rom[i]);
        }
        for (size_t i = 0; i < size; i++) {
            m1[i] = rom[static_cast<size_t>(M1AddressScramble(static_cast<int>(i), key))];
        }
    }

    // ---- NEO-PCM2 (the samples' bytes scrambled) ----
    // The two cartridges' own values (MAME's prot_pcm2.cpp table, entries 0 and 1, the only ones a game here uses; the
    // others are other games'): the address the samples start from, the XOR on the address, and 8 bytes XORed on the
    // data. A game added since has none here: its values are found at load (Pcm2Solve, below)
    enum class Pcm2 { Kof2002, Matrim };
    void Pcm2Swap(std::vector<uint8_t> &ym, Pcm2 kind) {
        static constexpr uint32_t kAddrs[2][2] = {{0x000000, 0xa5000}, {0xffce20, 0x01000}};
        static constexpr uint8_t kXor[2][8] = {{0xf9, 0xe0, 0x5d, 0xf3, 0xea, 0x92, 0xbe, 0xef}, {0xc4, 0x83, 0xa8, 0x5f, 0x21, 0x27, 0x64, 0xaf}};
        const int value = static_cast<int>(kind);
        if (ym.size() < 0x1000000) {
            return;
        }
        const std::vector<uint8_t> buf(ym.begin(), ym.begin() + 0x1000000);
        for (uint32_t i = 0; i < 0x1000000; i++) {
            uint32_t j = Bitswap(i, {23, 22, 21, 20, 19, 18, 17, 0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 16});
            j ^= kAddrs[value][1];
            const uint32_t d = (i + kAddrs[value][0]) & 0xFFFFFF;
            ym[j] = buf[d] ^ kXor[value][j & 7];
        }
    }

    // The NEO-PCM2 as SNK first wired it (MAME's prot_pcm2.cpp neo_pcm2_snk_1999): the two halves of each `span` bytes
    // of the samples changed over (an address line turned), nothing XORed. The span is found at load (Pcm2SnkSolve)
    void Pcm2SnkUnscramble(std::vector<uint8_t> &ym, uint32_t span) {
        for (size_t i = 0; i + span <= ym.size(); i += span) {
            std::swap_ranges(ym.begin() + static_cast<ptrdiff_t>(i), ym.begin() + static_cast<ptrdiff_t>(i + span / 2),
                             ym.begin() + static_cast<ptrdiff_t>(i + span / 2));
        }
    }
    // The span (4, 8, 16 or 32 bytes) by which the samples' first 64 KB have the CRC-32 `check` (game.cfg's sample_check),
    // the samples unscrambled with it. False: none has
    bool Pcm2SnkSolve(std::vector<uint8_t> &ym, uint32_t check) {
        if (ym.size() < 0x10000) {
            return false;
        }
        for (uint32_t span = 4; span <= 32; span *= 2) {
            std::vector<uint8_t> first(ym.begin(), ym.begin() + 0x10000);
            Pcm2SnkUnscramble(first, span);
            if (static_cast<uint32_t>(crc32(0, first.data(), static_cast<uInt>(first.size()))) == check) {
                Pcm2SnkUnscramble(ym, span);
                return true;
            }
        }
        return false;
    }

    // A game's NEO-PCM2 values found from the player's own set and never stored, the samples unscrambled with them. Trying
    // every value is out of reach, but the samples give most of it away, as some ADPCM bytes are far commoner than others:
    //  - the XORed byte is chosen by the low 3 bits of the sample's address, one of which is bit 16 of the place in the ROM
    //    counted from the start address. So the bytes' counts change every 64 KB, and where they do is the start address's
    //    low 16 bits: the place at which the counts of the two halves of each 128 KB are the most uneven
    //  - the counts of the 8 kinds of byte are the same counts in 8 orders: what lines each up with the first is its XOR
    //    against the first's. One byte is left to find
    //  - that byte, and where in the ROM the samples' first 256 are, by a checksum of them: the CRC-32 of the 128 at even
    //    addresses (a CRC-32 of XORed data is the data's CRC-32 XORed, so one pass over the ROM tries all 256)
    //  - that place is one of 256 pairs of the start address and the XOR on the address: the one by which 4096 bytes from
    //    all over the samples have their CRC-32
    // `sample_check` in game.cfg is the two checksums (of the samples as they are heard, not the values). False: not found
    constexpr uint32_t kSamples = 0x1000000;
    uint32_t Pcm2Place(uint32_t i) { // (bits 0 and 16 changed over)
        const uint32_t x = (i >> 16 ^ i) & 1;
        return i ^ (x | x << 16);
    }
    uint32_t Crc(const std::vector<uint8_t> &bytes) {
        return static_cast<uint32_t>(crc32(0, bytes.data(), static_cast<uInt>(bytes.size())));
    }
    bool Pcm2Solve(std::vector<uint8_t> &ym, uint32_t firstCheck, uint32_t allCheck) {
        if (ym.size() < kSamples) {
            return false;
        }
        constexpr uint32_t kTurn = 0x20000, kHalf = kTurn / 2, kStep = 2; // (the start address is even, no more)
        const std::vector<uint8_t> rom(ym.begin(), ym.begin() + kSamples);
        const auto at = [&](uint32_t place) { return rom[place & (kSamples - 1)]; };
        std::vector<int64_t> counts(2 * 4 * 256, 0); // (by half, by bits 1 and 2 of the place, by byte)
        const auto count = [&](int half, uint32_t place) -> int64_t & {
            return counts[static_cast<size_t>(half) * 1024 + (place >> 1 & 3) * 256 + at(place)];
        };
        const auto countHalves = [&](uint32_t start) {
            std::fill(counts.begin(), counts.end(), 0);
            for (uint32_t k = 0; k < kSamples; k++) {
                count((k & kHalf) ? 1 : 0, start + k)++;
            }
        };
        // The start address's low 16 bits (the sum of the counts' squares is the most where they are the most uneven)
        countHalves(0);
        int64_t uneven = 0, most = -1;
        for (const int64_t c : counts) {
            uneven += c * c;
        }
        const auto move = [&](uint32_t from, int half) {
            for (uint32_t turn = 0; turn < kSamples; turn += kTurn) {
                for (uint32_t k = 0; k < kStep; k++) {
                    int64_t &less = count(half, turn + from + k), &more = count(1 - half, turn + from + k);
                    uneven += 2 * (more - less) + 2;
                    less--;
                    more++;
                }
            }
        };
        uint32_t low = 0;
        for (uint32_t start = 0; start < kHalf; start += kStep) {
            if (uneven > most) {
                most = uneven;
                low = start;
            }
            move(start, 0);
            move(start + kHalf, 1);
        }
        // Each kind's XOR against the first's
        countHalves(low);
        uint8_t against[8] = {};
        for (size_t kind = 0; kind < 8; kind++) {
            // (counted by the place in the ROM, wanted by the place from the start address)
            const size_t counted = (kind & 4) | ((kind + (low >> 1)) & 3);
            int64_t best = -1;
            for (size_t x = 0; x < 256; x++) {
                int64_t alike = 0;
                for (size_t b = 0; b < 256; b++) {
                    alike += counts[b] * counts[counted * 256 + (b ^ x)];
                }
                if (alike > best) {
                    best = alike;
                    against[kind] = static_cast<uint8_t>(x);
                }
            }
        }
        // The last byte and the place of the first samples, then the two addresses
        constexpr uint32_t kFirst = 128, kAll = 4096;
        std::vector<uint8_t> first(kFirst), all(kAll);
        const uint32_t zeros = Crc(first);
        for (uint32_t half = 0; half < 2; half++) { // (the half of the 128 KB with the even addresses)
            uint32_t wanted[256];
            for (uint32_t x = 0; x < 256; x++) {
                for (uint32_t k = 0; k < kFirst; k++) {
                    first[k] = static_cast<uint8_t>(against[4 * half + (k & 3)] ^ x);
                }
                wanted[x] = firstCheck ^ Crc(first) ^ zeros;
            }
            for (uint32_t page = 0; page < 0x10000; page++) {
                // (the place's bits 8 to 15, 17 to 23 and 0)
                const uint32_t place = (page & 0xFF) << 8 | (page >> 8 & 0x7F) << 17 | page >> 15;
                const uint32_t from = place + low + half * kHalf;
                for (uint32_t k = 0; k < kFirst; k++) {
                    first[k] = at(from + 2 * k);
                }
                const uint32_t *found = std::find(wanted, wanted + 256, Crc(first));
                if (found == wanted + 256) {
                    continue;
                }
                uint8_t xors[8];
                for (uint32_t k = 0; k < 4; k++) {
                    xors[2 * k] = static_cast<uint8_t>(against[4 * half + k] ^ (found - wanted));
                    xors[2 * k + 1] = static_cast<uint8_t>(against[4 * (1 - half) + k] ^ (found - wanted));
                }
                for (uint32_t high = 0; high < kSamples; high += kHalf) {
                    const uint32_t start = high + low, turned = Pcm2Place((from - start) & (kSamples - 1));
                    const auto sample = [&](uint32_t address) {
                        return static_cast<uint8_t>(at(Pcm2Place(address ^ turned) + start) ^ xors[address & 7]);
                    };
                    for (uint32_t k = 0; k < kAll; k++) {
                        all[k] = sample((k * 0x10C5 + 0x35 * (k >> 3)) & (kSamples - 1));
                    }
                    if (Crc(all) == allCheck) {
                        for (uint32_t address = 0; address < kSamples; address++) {
                            ym[address] = sample(address);
                        }
                        return true;
                    }
                }
            }
        }
        return false;
    }

    // ---- KOF 2002's program (and Matrimelee's): the 4 MB above the first MB in 512 KB parts out of order ----
    void Kof2002Decrypt68k(std::vector<uint8_t> &p) {
        static constexpr uint32_t kSec[8] = {0x100000, 0x280000, 0x300000, 0x180000, 0x000000, 0x380000, 0x200000, 0x080000};
        const std::vector<uint8_t> src(p.begin() + 0x100000, p.begin() + 0x500000);
        for (uint32_t i = 0; i < 8; i++) {
            std::memcpy(&p[0x100000 + i * 0x80000], &src[kSec[i]], 0x80000);
        }
    }

    // ---- Samurai Shodown V Special's program: 8 MB in 16 x 512 KB parts out of order (MAME prot_kof2k2.cpp) ----
    void Samsh5spDecrypt68k(std::vector<uint8_t> &p) {
        static constexpr uint32_t kSec[16] = {
            0x000000, 0x080000, 0x500000, 0x480000, 0x600000, 0x580000, 0x700000, 0x280000,
            0x100000, 0x680000, 0x400000, 0x780000, 0x200000, 0x380000, 0x300000, 0x180000,
        };
        const std::vector<uint8_t> src(p.begin(), p.begin() + 0x800000);
        for (uint32_t i = 0; i < 16; i++) {
            std::memcpy(&p[i * 0x80000], &src[kSec[i]], 0x80000);
        }
    }

    // ---- Samurai Shodown V's: as the Special's, the parts in another order (MAME prot_kof2k2.cpp) ----
    void Samsho5Decrypt68k(std::vector<uint8_t> &p) {
        static constexpr uint32_t kSec[16] = {
            0x000000, 0x080000, 0x700000, 0x680000, 0x500000, 0x180000, 0x200000, 0x480000,
            0x300000, 0x780000, 0x600000, 0x280000, 0x100000, 0x580000, 0x400000, 0x380000,
        };
        const std::vector<uint8_t> src(p.begin(), p.begin() + 0x800000);
        for (uint32_t i = 0; i < 16; i++) {
            std::memcpy(&p[i * 0x80000], &src[kSec[i]], 0x80000);
        }
    }

    // ---- NEO-PVC (KOF 2003's program) ----
    // The program is XORed with 32 bytes over and over, one set for its first MB and another for the 7 MB after. They are
    // found from the player's own set and never stored: the commonest byte of a program is the FF of its empty places, so
    // at each of the 32 places the commonest byte is FF XORed with that place's (or 00, where the program's commonest
    // byte is its 00s: Metal Slug 5's first MB)
    void PvcUnmask(std::vector<uint8_t> &p, uint32_t from, uint32_t to, uint8_t commonest = 0xFF) {
        constexpr uint32_t kPlaces = 32;
        for (uint32_t place = 0; place < kPlaces; place++) {
            uint32_t counts[256] = {};
            for (uint32_t i = from + place; i < to; i += kPlaces) {
                counts[p[i]]++;
            }
            const uint8_t mask = static_cast<uint8_t>((std::max_element(counts, counts + 256) - counts) ^ commonest);
            for (uint32_t i = from + place; i < to; i += kPlaces) {
                p[i] ^= mask;
            }
        }
    }
    void Kof2003Decrypt68k(std::vector<uint8_t> &p) {
        // (the last MB by the second, as the ROMs have it)
        for (uint32_t i = 0; i < 0x100000; i++) {
            p[0x800000 + i] ^= p[(0x100002 | (i ^ 1)) ^ 1];
        }
        PvcUnmask(p, 0, 0x100000);
        PvcUnmask(p, 0x100000, 0x800000);
        // (8 of the 32 data lines of each pair of words changed over: the first word's high byte, the second's low)
        for (uint32_t i = 0x100000; i < 0x800000; i += 4) {
            const uint32_t pair = Bitswap(static_cast<uint32_t>(p[i] | p[i + 3] << 8), {15, 14, 13, 12, 5, 4, 7, 6, 9, 8, 11, 10, 3, 2, 1, 0});
            p[i] = static_cast<uint8_t>(pair);
            p[i + 3] = static_cast<uint8_t>(pair >> 8);
        }
        // (the address lines: the first MB in 64 KB parts, the rest in blocks of 256 bytes within each MB; and the MB that
        // comes first after the fixed one is the last)
        const std::vector<uint8_t> src(p.begin(), p.begin() + 0x900000);
        for (uint32_t i = 0; i < 16; i++) {
            std::memcpy(&p[i << 16], &src[Bitswap(i, {0, 1, 2, 3}) << 16], 0x10000);
        }
        for (uint32_t i = 0x100000; i < 0x900000; i += 0x100) {
            const uint32_t from = (i & 0xF00000) | ((i & 0xF00) ^ 0x800) | Bitswap(i >> 12 & 0xFF, {4, 5, 6, 7, 1, 0, 3, 2}) << 12;
            std::memcpy(&p[i >= 0x800000 ? i - 0x700000 : i + 0x100000], &src[from], 0x100);
        }
    }

    // Metal Slug 5's (MAME src/devices/bus/neogeo/prot_pvc.cpp, mslug5_decrypt_68k): KOF 2003's kind of scramble on
    // an 8 MB program, with other data lines and address lines, and no ninth MB
    void Mslug5Decrypt68k(std::vector<uint8_t> &p) {
        PvcUnmask(p, 0, 0x100000, 0x00);
        PvcUnmask(p, 0x100000, 0x800000);
        for (uint32_t i = 0x100000; i < 0x800000; i += 4) {
            const uint32_t pair = Bitswap(static_cast<uint32_t>(p[i] | p[i + 3] << 8), {15, 14, 13, 12, 10, 11, 8, 9, 6, 7, 4, 5, 3, 2, 1, 0});
            p[i] = static_cast<uint8_t>(pair);
            p[i + 3] = static_cast<uint8_t>(pair >> 8);
        }
        // (the first MB in 64 KB parts, the rest in blocks of 256 bytes within each MB; and the last MB comes first
        // after the fixed one)
        const std::vector<uint8_t> src(p.begin(), p.begin() + 0x800000);
        for (uint32_t i = 0; i < 16; i++) {
            std::memcpy(&p[i << 16], &src[Bitswap(i, {1, 0, 3, 2}) << 16], 0x10000);
        }
        for (uint32_t i = 0x100000; i < 0x800000; i += 0x100) {
            const uint32_t from = (i & 0xF00000) | ((i & 0xF00) ^ 0x700) | Bitswap(i >> 12 & 0xFF, {5, 4, 7, 6, 1, 0, 3, 2}) << 12;
            std::memcpy(&p[i >= 0x700000 ? i - 0x600000 : i + 0x100000], &src[from], 0x100);
        }
    }

    // SVC Chaos's (MAME src/devices/bus/neogeo/prot_pvc.cpp, svc_px_decrypt): Metal Slug 5's data lines and KOF 2003's
    // blocks, but for the line turned in them, on an 8 MB program
    void SvcDecrypt68k(std::vector<uint8_t> &p) {
        PvcUnmask(p, 0, 0x100000);
        PvcUnmask(p, 0x100000, 0x800000);
        for (uint32_t i = 0x100000; i < 0x800000; i += 4) {
            const uint32_t pair = Bitswap(static_cast<uint32_t>(p[i] | p[i + 3] << 8), {15, 14, 13, 12, 10, 11, 8, 9, 6, 7, 4, 5, 3, 2, 1, 0});
            p[i] = static_cast<uint8_t>(pair);
            p[i + 3] = static_cast<uint8_t>(pair >> 8);
        }
        const std::vector<uint8_t> src(p.begin(), p.begin() + 0x800000);
        for (uint32_t i = 0; i < 16; i++) {
            std::memcpy(&p[i << 16], &src[Bitswap(i, {2, 3, 0, 1}) << 16], 0x10000);
        }
        for (uint32_t i = 0x100000; i < 0x800000; i += 0x100) {
            const uint32_t from = (i & 0xF00000) | ((i & 0xF00) ^ 0xA00) | Bitswap(i >> 12 & 0xFF, {4, 5, 6, 7, 1, 0, 3, 2}) << 12;
            std::memcpy(&p[i >= 0x700000 ? i - 0x600000 : i + 0x100000], &src[from], 0x100);
        }
    }

    // ---- SMA (Garou's) ----
    uint16_t Pw(const std::vector<uint8_t> &p, uint32_t i) {
        return static_cast<uint16_t>(p[2 * i] << 8 | p[2 * i + 1]);
    }
    void Spw(std::vector<uint8_t> &p, uint32_t i, uint16_t v) {
        p[2 * i] = static_cast<uint8_t>(v >> 8);
        p[2 * i + 1] = static_cast<uint8_t>(v);
    }

    void GarouDecrypt68k(std::vector<uint8_t> &p) {
        // (the data lines across the banks, from 100000)
        for (uint32_t i = 0x100000 / 2; i < (0x100000 + 0x800000) / 2; i++) {
            Spw(p, i, static_cast<uint16_t>(Bitswap(Pw(p, i), {13, 12, 14, 10, 8, 2, 3, 1, 5, 9, 11, 4, 15, 0, 6, 7})));
        }
        // (the fixed part, 000000-0BFFFF, from 710000)
        for (uint32_t i = 0; i < 0x0C0000 / 2; i++) {
            Spw(p, i, Pw(p, 0x710000 / 2 + Bitswap(i, {18, 4, 5, 16, 14, 7, 9, 6, 13, 17, 15, 3, 1, 2, 12, 11, 8, 10, 0})));
        }
        // (the banks' address lines, in blocks of 32 KB)
        std::vector<uint16_t> block(0x8000 / 2);
        for (uint32_t i = 0; i < 0x800000 / 2; i += 0x8000 / 2) {
            for (uint32_t j = 0; j < 0x8000 / 2; j++) {
                block[j] = Pw(p, 0x100000 / 2 + i + j);
            }
            for (uint32_t j = 0; j < 0x8000 / 2; j++) {
                Spw(p, 0x100000 / 2 + i + j, block[Bitswap(j, {9, 4, 8, 3, 13, 6, 2, 7, 0, 12, 1, 11, 10, 5})]);
            }
        }
    }

    // KOF '99's and KOF 2000's (MAME src/devices/bus/neogeo/sma.cpp): their banks' words' data lines, the banks' address
    // lines in blocks of 2 KB, and the fixed part, 000000-0BFFFF, moved from the banks' end (KOF '99's from 700000,
    // KOF 2000's from 73A000). Checked by the cartridge's header, "NEO-GEO" at 000100, as the fixed part's place
    void SmaDecrypt68k(std::vector<uint8_t> &p, std::initializer_list<int> data, uint32_t banked,
                       std::initializer_list<int> blocks, uint32_t fixedFrom, std::initializer_list<int> fixed) {
        for (uint32_t i = 0x100000 / 2; i < (0x100000 + 0x800000) / 2; i++) {
            Spw(p, i, static_cast<uint16_t>(Bitswap(Pw(p, i), data)));
        }
        std::vector<uint16_t> block(0x800 / 2);
        for (uint32_t i = 0; i < banked / 2; i += 0x800 / 2) {
            for (uint32_t j = 0; j < 0x800 / 2; j++) {
                block[j] = Pw(p, 0x100000 / 2 + i + j);
            }
            for (uint32_t j = 0; j < 0x800 / 2; j++) {
                Spw(p, 0x100000 / 2 + i + j, block[Bitswap(j, blocks)]);
            }
        }
        for (uint32_t i = 0; i < 0x0C0000 / 2; i++) {
            Spw(p, i, Pw(p, fixedFrom / 2 + Bitswap(i, fixed)));
        }
    }
    void Kof99Decrypt68k(std::vector<uint8_t> &p) {
        SmaDecrypt68k(p, {13, 7, 3, 0, 9, 4, 5, 6, 1, 12, 8, 14, 10, 11, 2, 15}, 0x600000, {10, 6, 2, 4, 9, 8, 3, 1, 7, 0, 5}, 0x700000,
                      {18, 11, 6, 14, 17, 16, 5, 8, 10, 12, 0, 4, 3, 2, 7, 9, 15, 13, 1});
    }
    void Kof2000Decrypt68k(std::vector<uint8_t> &p) {
        SmaDecrypt68k(p, {12, 8, 11, 3, 15, 14, 7, 0, 10, 13, 6, 5, 9, 2, 1, 4}, 0x63A000, {10, 4, 1, 3, 8, 6, 2, 7, 0, 9, 5},
                      0x73A000, {18, 8, 4, 15, 13, 3, 14, 16, 2, 6, 17, 7, 12, 10, 0, 5, 11, 1, 9});
    }

    // Metal Slug 3's (MAME src/devices/bus/neogeo/prot_sma.cpp, mslug3_decrypt_68k): Garou's three steps with its own
    // lines, the fixed part from 5D0000 and the banks' address lines in blocks of 64 KB
    void Mslug3Decrypt68k(std::vector<uint8_t> &p) {
        for (uint32_t i = 0x100000 / 2; i < (0x100000 + 0x800000) / 2; i++) {
            Spw(p, i, static_cast<uint16_t>(Bitswap(Pw(p, i), {4, 11, 14, 3, 1, 13, 0, 7, 2, 8, 12, 15, 10, 9, 5, 6})));
        }
        for (uint32_t i = 0; i < 0x0C0000 / 2; i++) {
            Spw(p, i, Pw(p, 0x5D0000 / 2 + Bitswap(i, {18, 15, 2, 1, 13, 3, 0, 9, 6, 16, 4, 11, 5, 7, 12, 17, 14, 10, 8})));
        }
        std::vector<uint16_t> block(0x10000 / 2);
        for (uint32_t i = 0; i < 0x800000 / 2; i += 0x10000 / 2) {
            for (uint32_t j = 0; j < 0x10000 / 2; j++) {
                block[j] = Pw(p, 0x100000 / 2 + i + j);
            }
            for (uint32_t j = 0; j < 0x10000 / 2; j++) {
                Spw(p, 0x100000 / 2 + i + j, block[Bitswap(j, {2, 11, 0, 14, 6, 4, 13, 8, 9, 3, 10, 7, 5, 12, 1})]);
            }
        }
    }

    uint32_t GarouBank(uint16_t select) {
        static constexpr uint32_t kOffsets[64] = {
            0x000000, 0x100000, 0x200000, 0x300000, 0x280000, 0x380000, 0x2d0000, 0x3d0000, 0x2f0000, 0x3f0000, 0x400000,
            0x500000, 0x420000, 0x520000, 0x440000, 0x540000, 0x498000, 0x598000, 0x4a0000, 0x5a0000, 0x4a8000, 0x5a8000,
            0x4b0000, 0x5b0000, 0x4b8000, 0x5b8000, 0x4c0000, 0x5c0000, 0x4c8000, 0x5c8000, 0x4d0000, 0x5d0000, 0x458000,
            0x558000, 0x460000, 0x560000, 0x468000, 0x568000, 0x470000, 0x570000, 0x478000, 0x578000, 0x480000, 0x580000,
            0x488000, 0x588000, 0x490000, 0x590000, 0x5d0000, 0x5d8000, 0x5e0000, 0x5e8000, 0x5f0000, 0x5f8000, 0x600000};
        return 0x100000 + kOffsets[Bitswap(select, {12, 14, 6, 7, 9, 5})];
    }

    // (KOF '99's and KOF 2000's banks, as the MiSTer core's neo_sma.sv has them: the place each 6 bits of the written word
    // choose, from 100000; past the table's end, the first)
    uint32_t Kof99Bank(uint16_t select) {
        static constexpr uint32_t kOffsets[] = {
            0x000000, 0x100000, 0x200000, 0x300000, 0x3cc000, 0x4cc000, 0x3f2000, 0x4f2000, 0x407800, 0x507800, 0x40d000,
            0x50d000, 0x417800, 0x517800, 0x420800, 0x520800, 0x424800, 0x524800, 0x429000, 0x529000, 0x42e800, 0x52e800,
            0x431800, 0x531800, 0x54d000, 0x551000, 0x567000, 0x592800, 0x588800, 0x581800, 0x599800, 0x594800, 0x598000};
        const uint32_t i = Bitswap(select, {5, 12, 10, 8, 6, 14});
        return 0x100000 + (i < std::size(kOffsets) ? kOffsets[i] : 0);
    }
    uint32_t Kof2000Bank(uint16_t select) {
        static constexpr uint32_t kOffsets[] = {
            0x000000, 0x100000, 0x200000, 0x300000, 0x3f7800, 0x4f7800, 0x3ff800, 0x4ff800, 0x407800, 0x507800, 0x40f800,
            0x50f800, 0x416800, 0x516800, 0x41d800, 0x51d800, 0x424000, 0x524000, 0x523800, 0x623800, 0x526000, 0x626000,
            0x528000, 0x628000, 0x52a000, 0x62a000, 0x52b800, 0x62b800, 0x52d000, 0x62d000, 0x52e800, 0x62e800, 0x618000,
            0x619000, 0x61a000, 0x61a800};
        const uint32_t i = Bitswap(select, {5, 10, 3, 7, 14, 15});
        return 0x100000 + (i < std::size(kOffsets) ? kOffsets[i] : 0);
    }
    uint32_t Mslug3Bank(uint16_t select) {
        static constexpr uint32_t kOffsets[] = {
            0x000000, 0x020000, 0x040000, 0x060000, 0x070000, 0x090000, 0x0b0000, 0x0d0000, 0x0e0000, 0x0f0000, 0x120000,
            0x130000, 0x140000, 0x150000, 0x180000, 0x190000, 0x1a0000, 0x1b0000, 0x1e0000, 0x1f0000, 0x200000, 0x210000,
            0x240000, 0x250000, 0x260000, 0x270000, 0x2a0000, 0x2b0000, 0x2c0000, 0x2d0000, 0x300000, 0x310000, 0x320000,
            0x330000, 0x360000, 0x370000, 0x380000, 0x390000, 0x3c0000, 0x3d0000, 0x400000, 0x410000, 0x440000, 0x450000,
            0x460000, 0x470000, 0x4a0000, 0x4b0000, 0x4c0000};
        const uint32_t i = Bitswap(select, {9, 3, 6, 15, 12, 14});
        return 0x100000 + (i < std::size(kOffsets) ? kOffsets[i] : 0);
    }

    // ---- KOF '98's ----
    // 242-P1's 2 MB hold the program's first MB in two halves, its words moved about in each 512-byte block from 000800
    // (the two halves' 256 bytes changed over, and within them the words in an order of their own, which differs in
    // 080000-0BFFFF and from 0C0000 on); 242-SP2's 4 MB, the banks, then follow it at 100000
    void Kof98Decrypt68k(std::vector<uint8_t> &p) {
        static constexpr uint32_t kSec[] = {0x000000, 0x100000, 0x000004, 0x100004, 0x10000A, 0x00000A, 0x10000E, 0x00000E};
        static constexpr uint32_t kPos[] = {0x000, 0x004, 0x00A, 0x00E};
        const std::vector<uint8_t> d(p.begin(), p.begin() + 0x200000);
        auto move = [&](uint32_t to, uint32_t from) { std::memcpy(&p[to], &d[from], 2); };
        for (uint32_t i = 0x800; i < 0x100000; i += 0x200) {
            for (uint32_t j = 0; j < 0x100; j += 0x10) {
                for (uint32_t k = 0; k < 16; k += 2) {
                    move(i + j + k, i + j + kSec[k / 2] + 0x100);
                    move(i + j + k + 0x100, i + j + kSec[k / 2]);
                }
                if (i >= 0x080000 && i < 0x0C0000) {
                    for (uint32_t q : kPos) {
                        move(i + j + q, i + j + q);
                        move(i + j + q + 0x100, i + j + q + 0x100);
                    }
                } else if (i >= 0x0C0000) {
                    for (uint32_t q : kPos) {
                        move(i + j + q, i + j + q + 0x100);
                        move(i + j + q + 0x100, i + j + q);
                    }
                }
            }
            move(i + 0x000, i + 0x000);
            move(i + 0x002, i + 0x100000);
            move(i + 0x100, i + 0x100);
            move(i + 0x102, i + 0x100100);
        }
        std::memmove(&p[0x100000], &p[0x200000], 0x400000);
        p.resize(0x500000);
    }
} // namespace

bool NeoGeo::Protect(const std::string &kind, const std::string &spriteCheck, const std::string &sampleCheck) {
    const size_t atPos = spriteCheck.find('@');
    const uint32_t check = static_cast<uint32_t>(std::strtoul(spriteCheck.c_str(), nullptr, 16));
    const size_t checkFromEnd =
        atPos != std::string::npos ? static_cast<size_t>(std::strtoul(spriteCheck.c_str() + atPos + 1, nullptr, 16)) : kCheckFromEnd;
    if (kind.empty()) {
        cart = Cart::Plain;
        return true;
    }
    if (kind == "cmc42") {
        // Plain 68000, Z80 and ADPCM with SNK's CMC42 (sprites encrypted, 128 KB unbanked fix tiles cut from the
        // sprites' end: MAME's cmc42_neogeo_state with fixed_layer_bank_type 0, MiSTer romsets.xml with no cmc)
        if (sprites.size() < 0x20000) {
            return false;
        }
        const int key = CmcSolveKey(kCmc42, sprites, check, checkFromEnd);
        if (key < 0) {
            return false;
        }
        CmcGfxDecrypt(kCmc42, sprites, key);
        CmcFixFromSprites(sprites, fix, 0x20000);
        video.fixBankType = 0;
        cart = Cart::Plain;
        return true;
    }
    if (kind == "svcplus" || kind == "svcsplus") {
        // SVC Chaos Plus and Super Plus: no SNK chips, the ROMs' lines out of order (machine/neogeo_bootleg.cpp). The
        // Super Plus has the NEO-PVC's RAM and registers; the Plus banks at 2FFFF0 as any plain cartridge
        const bool super = kind == "svcsplus";
        if (sprites.size() != 0x4000000 || fix.size() != 0x20000 || !bootleg::Program(kind, program)) {
            return false;
        }
        bootleg::SpriteTiles(sprites);
        super ? bootleg::FixBits(fix) : bootleg::FixHalves(fix);
        bootleg::SwapBytes(adpcmA);
        bootleg::SoundHalves(m1);
        video.fixBankType = 0;
        cart = super ? Cart::Pvc : Cart::Plain;
        PvcReset();
        return true;
    }
    if (kind == "kog") {
        if (fix.size() != 0x20000 || !bootleg::Program(kind, program)) {
            return false;
        }
        bootleg::SpriteHalves(sprites);
        bootleg::FixHalves(fix);
        cart = Cart::Plain;
        return true;
    }
    if (kind == "mslugx") {
        // (Metal Slug X: a plain program, banked at 2FFFF0 as any, with a protection chip beside it: MslugxRead)
        if (program.size() < 0x100000) {
            return false;
        }
        cart = Cart::Mslugx;
        return true;
    }
    if (kind == "brezza") {
        // (a plain program with RAM and ports beside it: CartRead)
        cart = Cart::Brezza;
        backup.resize(0x10000 + kBrezzaRam, 0);
        return true;
    }
    if (kind == "ct0") {
        // (a plain program with the PRO-CT0 security chip beside it: Ct0Write, Ct0Byte)
        cart = Cart::Ct0;
        return true;
    }
    if (kind == "kof98" && program.size() >= 0x600000) {
        Kof98Decrypt68k(program);
        overlaidRom[0] = Pw(program, 0x100 / 2);
        overlaidRom[1] = Pw(program, 0x102 / 2);
        cart = Cart::Kof98;
        return true;
    }
    if (kind == "matrim" || kind == "kof2002" || kind == "kf2k2mp2") {
        // (as MAME's matrim and kof2002 (src/devices/bus/neogeo/kof2k2.cpp): the program's parts put in order, the samples
        // unscrambled, the sprites decrypted with the game's key, the fix tiles cut from the sprites' end, the Z80's
        // program decrypted. Their banking is the board's plain one, at 2FFFF0. The core's differs: any byte written to
        // 200000-2FFFFF banks, a bank past the 4 MB seen again from the first. Matrimelee's start (234-24A) writes 7 to
        // 2FFFF0 and 6 to 25FFF0, then the word it read at 2FFFF0 (0 in every bank) back, with nothing read from there
        // between: bank 0 either way)
        if (program.size() < 0x500000 || sprites.size() != 0x4000000 || adpcmA.size() < 0x1000000 || m1.size() < 0x10000) {
            return false;
        }
        const bool plus = kind == "kf2k2mp2"; // (KOF 2002 Magic Plus II: its program in an order of its own, its own fix tiles)
        const bool kof2002 = plus || kind == "kof2002";
        const int key = CmcSolveKey(kCmc50, sprites, check);
        if (key < 0) {
            return false;
        }
        if (!plus) {
            Kof2002Decrypt68k(program);
        } else if (fix.size() != 0x20000 || !bootleg::Program(kind, program)) {
            return false;
        }
        Pcm2Swap(adpcmA, kof2002 ? Pcm2::Kof2002 : Pcm2::Matrim);
        CmcGfxDecrypt(kCmc50, sprites, key);
        if (kof2002) {
            // KOF 2002's fix tiles: the last 128 KB of the sprites, not banked. MAME's kof2002 has a 128 KB fixed region
            // and its cartridge's fixed_layer_bank_type 0; the MiSTer core is the same: romsets.xml gives kof2002 no cmc,
            // so its loader sets the CMC chip to 0, and neo_cmc.v with TYPE 0 holds BANK at 0 (`if(~^TYPE) BANK <= 0`):
            // sdram_mux.sv then reads every fix tile from the S region's first 128 KB, which is what a MiSTer kof2002
            // set's 128 KB srom holds (the same bytes as these)
            if (plus) {
                bootleg::FixHalves(fix);
            } else {
                CmcFixFromSprites(sprites, fix, 0x20000);
            }
            video.fixBankType = 0;
        } else {
            CmcFixFromSprites(sprites, fix, 0x80000);
            // (NEO-CMC's banking for each six columns: the core's neo_cmc TYPE 2, MAME's fixed_layer_bank_type 2)
            video.fixBankType = 2;
        }
        Cmc50M1Decrypt(m1);
        cart = Cart::Plain;
        return true;
    }
    if (kind == "cmc50" || kind == "jockeygp") {
        // Plain 68000 program and samples with SNK's CMC50: the sprites and the Z80's program encrypted, the fix tiles the
        // sprites' last 128 KB, not banked (KOF 2001: MAME's fixed_layer_bank_type 0; the core's romsets.xml names no cmc).
        // Jockey Grand Prix is the same on BrezzaSoft's cartridge ("brezza")
        const int key = CmcSolveKey(kCmc50, sprites, check);
        if (key < 0 || m1.size() < 0x10000) {
            return false;
        }
        CmcGfxDecrypt(kCmc50, sprites, key);
        if (fix.empty()) { // (a hack may have its own: KOF 2001 Plus)
            CmcFixFromSprites(sprites, fix, 0x20000);
        }
        video.fixBankType = 0;
        Cmc50M1Decrypt(m1);
        cart = Cart::Plain;
        if (kind == "jockeygp") {
            cart = Cart::Brezza;
            backup.resize(0x10000 + kBrezzaRam, 0);
        }
        return true;
    }
    if (kind == "mslug4" || kind == "rotd") {
        // Metal Slug 4 (MAME's mslug4): a plain program; SNK's CMC50 (sprites and the Z80's program encrypted, the fix
        // tiles the sprites' last 512 KB, banked a line at a time as Garou's: the core's romsets.xml cmc 1, MAME's
        // fixed_layer_bank_type 1) and the NEO-PCM2 of 1999 (the samples' halves changed over: Pcm2SnkSolve).
        // Rage of the Dragons (MAME's rotd) is the same but for its fix tiles: the sprites' last 128 KB, not banked (the
        // core's romsets.xml names no cmc)
        const bool rotd = kind == "rotd";
        const int key = CmcSolveKey(kCmc50, sprites, check, checkFromEnd);
        if (key < 0 || m1.size() < 0x10000 || !Pcm2SnkSolve(adpcmA, static_cast<uint32_t>(std::strtoul(sampleCheck.c_str(), nullptr, 16)))) {
            return false;
        }
        CmcGfxDecrypt(kCmc50, sprites, key);
        CmcFixFromSprites(sprites, fix, rotd ? 0x20000 : 0x80000);
        video.fixBankType = rotd ? 0 : 1;
        Cmc50M1Decrypt(m1);
        cart = Cart::Plain;
        return true;
    }
    if (kind == "mslug5") {
        // Metal Slug 5 (MAME src/devices/bus/neogeo/pvc.cpp): the NEO-PVC's program, the NEO-PCM2's samples (their values
        // found here), and the CMC50's sprites and Z80 program. Its fix tiles are the sprites' last 128 KB, not
        // banked: the 384 KB before them are empty, though the game writes Garou's banks into its fix map (MAME's
        // fixed_layer_bank_type 1), and the core's romsets.xml names no cmc for the set
        if (program.size() < 0x800000 || sprites.size() != 0x4000000 || adpcmA.size() < 0x1000000 || m1.size() < 0x10000) {
            return false;
        }
        Mslug5Decrypt68k(program);
        if (std::memcmp(&program[0x100], "NEO-GEO", 7) != 0) { // (every cartridge's header: the XORs found are right)
            return false;
        }
        const int key = CmcSolveKey(kCmc50, sprites, check, checkFromEnd);
        const size_t second = sampleCheck.find(',');
        if (key < 0 || second == std::string::npos ||
            !Pcm2Solve(adpcmA, static_cast<uint32_t>(std::strtoul(sampleCheck.c_str(), nullptr, 16)),
                       static_cast<uint32_t>(std::strtoul(sampleCheck.c_str() + second + 1, nullptr, 16)))) {
            return false;
        }
        CmcGfxDecrypt(kCmc50, sprites, key);
        CmcFixFromSprites(sprites, fix, 0x20000);
        video.fixBankType = 0;
        Cmc50M1Decrypt(m1);
        cart = Cart::Pvc;
        PvcReset();
        return true;
    }
    if (kind == "samsh5sp" || kind == "samsho5") {
        // Samurai Shodown V Special (MAME src/devices/bus/neogeo/kof2k2.cpp): its 8 MB program in 512 KB parts out of
        // order, the NEO-PCM2's samples (their values found here), and the CMC50's sprites and Z80 program. Its fix
        // tiles are the sprites' last 128 KB, not banked: the game never writes a bank into its fix map, and the core's
        // romsets.xml names no cmc for the set (MAME gives it Garou's fixed_layer_bank_type 1). Samurai Shodown V (samsho5)
        // is the same cartridge with its parts in another order
        if (program.size() < 0x800000 || sprites.size() != 0x4000000 || adpcmA.size() < 0x1000000 || m1.size() < 0x10000) {
            return false;
        }
        const int key = CmcSolveKey(kCmc50, sprites, check);
        if (key < 0) {
            return false;
        }
        const size_t second = sampleCheck.find(',');
        if (second == std::string::npos ||
            !Pcm2Solve(adpcmA, static_cast<uint32_t>(std::strtoul(sampleCheck.c_str(), nullptr, 16)),
                       static_cast<uint32_t>(std::strtoul(sampleCheck.c_str() + second + 1, nullptr, 16)))) {
            return false;
        }
        if (kind == "samsho5") {
            Samsho5Decrypt68k(program);
        } else {
            Samsh5spDecrypt68k(program);
        }
        CmcGfxDecrypt(kCmc50, sprites, key);
        CmcFixFromSprites(sprites, fix, 0x20000);
        video.fixBankType = 0;
        Cmc50M1Decrypt(m1);
        cart = Cart::Plain;
        return true;
    }
    if (kind == "kof2003" || kind == "svc" || kind == "kf2k3upl") {
        // KOF 2003 and SVC Chaos (MAME src/devices/bus/neogeo/pvc.cpp): the NEO-PVC's program, the NEO-PCM2's samples, the
        // CMC50's sprites and Z80 program, and Matrimelee's larger fix set with its banks (MAME's fixed_layer_bank_type 2,
        // the core's cmc 2)
        // The King of Fighters 2004 Ultra Plus, a bootleg of KOF 2003, has its sprites and samples as they are, its program
        // in an order of its own, its sound program plain and 128 KB of fix tiles, not banked
        const bool svc = kind == "svc", ultra = kind == "kf2k3upl";
        if (program.size() < (svc || ultra ? 0x800000u : 0x900000u) || sprites.size() != 0x4000000 || adpcmA.size() < 0x1000000 || m1.size() < 0x10000) {
            return false;
        }
        if (ultra) {
            if (fix.size() != 0x20000 || !bootleg::Program(kind, program)) {
                return false;
            }
        } else if (svc) {
            SvcDecrypt68k(program);
        } else {
            Kof2003Decrypt68k(program);
        }
        if (std::memcmp(&program[0x100], "NEO-GEO", 7) != 0) { // (every cartridge's header: the XORs found are right)
            return false;
        }
        const int key = CmcSolveKey(kCmc50, sprites, check);
        const size_t second = sampleCheck.find(',');
        if (key < 0 || second == std::string::npos ||
            !Pcm2Solve(adpcmA, static_cast<uint32_t>(std::strtoul(sampleCheck.c_str(), nullptr, 16)),
                       static_cast<uint32_t>(std::strtoul(sampleCheck.c_str() + second + 1, nullptr, 16)))) {
            return false;
        }
        CmcGfxDecrypt(kCmc50, sprites, key);
        if (ultra) {
            bootleg::FixBits(fix);
            video.fixBankType = 0;
        } else {
            CmcFixFromSprites(sprites, fix, 0x80000);
            video.fixBankType = 2;
            Cmc50M1Decrypt(m1);
        }
        cart = Cart::Pvc;
        pvcByte = ultra;
        PvcReset();
        return true;
    }
    if ((kind != "garou" && kind != "kof99" && kind != "kof2000" && kind != "mslug3") || program.size() < 0x900000) {
        return false;
    }
    // (KOF 2000's sprites and Z80 program are the CMC50's; Garou's and KOF '99's sprites the CMC42's, their Z80's plain)
    const bool kof2000 = kind == "kof2000";
    const int key = CmcSolveKey(kof2000 ? kCmc50 : kCmc42, sprites, check, checkFromEnd);
    if (key < 0 || (kof2000 && m1.size() < 0x10000)) {
        return false;
    }
    if (kind == "garou") {
        GarouDecrypt68k(program);
        sma = Sma::Garou;
    } else if (kind == "kof99") {
        Kof99Decrypt68k(program);
        sma = Sma::Kof99;
    } else if (kind == "mslug3") {
        Mslug3Decrypt68k(program);
        sma = Sma::Mslug3;
    } else {
        Kof2000Decrypt68k(program);
        sma = Sma::Kof2000;
    }
    if (std::memcmp(&program[0x100], "NEO-GEO", 7) != 0) { // (every cartridge's header: the fixed part is in its place)
        return false;
    }
    CmcGfxDecrypt(kof2000 ? kCmc50 : kCmc42, sprites, key);
    if (kind == "kof99") {
        // (KOF '99's fix tiles: the sprites' last 128 KB, not banked; the core's romsets.xml names no cmc for it)
        CmcFixFromSprites(sprites, fix, 0x20000);
        video.fixBankType = 0;
    } else {
        // (Garou's and Metal Slug 3's larger fix set, banked a line at a time, and KOF 2000's, banked as KOF 2003's (the core's cmc 2): 512 KB
        // from the sprites' end)
        CmcFixFromSprites(sprites, fix, 0x80000);
        video.fixBankType = kof2000 ? 2 : 1;
    }
    if (kof2000) {
        Cmc50M1Decrypt(m1);
    }
    cart = Cart::Sma;
    return true;
}

// The NEO-PVC, as the MiSTer core's neo_pvc.v has it: 8 KB of RAM at 2FE000-2FFFFF, whose last 32 bytes are its
// registers. A colour as the palette has it, written to 2FFFE0, is read apart at 2FFFE2 (green, blue) and 2FFFE4 (shadow, red),
// and one written apart at 2FFFE8 and 2FFFEA is read whole at 2FFFEC; 2FFFF0 and 2FFFF2 are the bank's place in the
// program in bytes, from 100000 (2FFFF0's low byte reads A0). A register only written reads as the RAM under it
constexpr uint32_t kPvcRam = 0x2FE000, kPvcPorts = 0x2FFFE0;

void NeoGeo::PvcReset() {
    if (cart != Cart::Pvc) {
        return;
    }
    for (uint32_t i = 0; i < sizeof pvc.ram; i++) {
        pvc.ram[i] = static_cast<uint8_t>(i >> 1); // (the core's reset writes each word's own address in both its bytes)
    }
    l.bankBase = 0x100000;
}

void NeoGeo::PvcWrite(uint32_t a, uint16_t value, bool high, bool low) {
    a &= ~1u;
    if (a < kPvcRam) {
        return;
    }
    uint8_t *at = &pvc.ram[a - kPvcRam];
    if (high) {
        at[0] = static_cast<uint8_t>(value >> 8);
    }
    if (low) {
        at[1] = static_cast<uint8_t>(value);
    }
    if (a < kPvcPorts) {
        return;
    }
    // (each half of a register taken as its byte is written)
    const uint32_t v = value;
    auto put = [](uint16_t &to, uint32_t mask, uint32_t bits) { to = static_cast<uint16_t>((to & ~mask) | (bits & mask)); };
    uint32_t bank = l.bankBase - 0x100000;
    switch (a) {
    case 0x2FFFE0:
        if (high) {
            put(pvc.greenBlue, 0x0101, (v >> 12 & 1) | (v >> 5 & 0x100));
            put(pvc.shadowRed, 0x011F, (v >> 7 & 0x1E) | (v >> 14 & 1) | (v >> 7 & 0x100));
        }
        if (low) {
            put(pvc.greenBlue, 0x1E1E, (v << 1 & 0x1E) | (v << 5 & 0x1E00));
        }
        break;
    case 0x2FFFE8:
        if (high) {
            put(pvc.packed, 0x20F0, (v << 5 & 0x2000) | (v >> 5 & 0xF0));
        }
        if (low) {
            put(pvc.packed, 0x100F, (v << 12 & 0x1000) | (v >> 1 & 0x0F));
        }
        break;
    case 0x2FFFEA:
        if (high) {
            put(pvc.packed, 0x8000, v << 7);
        }
        if (low) {
            put(pvc.packed, 0x4F00, (v << 14 & 0x4000) | (v << 7 & 0x0F00));
        }
        break;
    case 0x2FFFF0:
        if (high) {
            bank = (bank & 0xFFFF00) | (v >> 8 & 0xFE);
        }
        break;
    case 0x2FFFF2:
        if (high) {
            bank = (bank & 0x00FFFF) | (v << 8 & 0x7F0000);
        }
        if (low) {
            bank = (bank & 0xFF00FF) | (v << 8 & 0x00FF00);
        }
        break;
    default: break;
    }
    l.bankBase = 0x100000 + bank;
    if ((a == 0x2FFFF0 || a == 0x2FFFF2) && banks.size() < 512 && std::find(banks.begin(), banks.end(), l.bankBase) == banks.end()) {
        banks.push_back(l.bankBase);
    }
    if (pvcByte) {
        CartOverlay();
    }
}

uint32_t NeoGeo::SmaBank(uint16_t select) const {
    const uint32_t base = sma == Sma::Kof99     ? Kof99Bank(select)
                          : sma == Sma::Kof2000 ? Kof2000Bank(select)
                          : sma == Sma::Mslug3  ? Mslug3Bank(select)
                                                : GarouBank(select);
    return base < program.size() ? base : 0x100000;
}

const std::vector<uint32_t> &NeoGeo::ProgramBanks() const {
    if (cart == Cart::Pvc || !banks.empty()) {
        return banks; // (a PVC board's can be at any offset: those its program has asked for)
    }
    if (cart == Cart::Sma) {
        for (uint32_t select = 0; select < 0x10000; select++) {
            banks.push_back(SmaBank(static_cast<uint16_t>(select)));
        }
        std::sort(banks.begin(), banks.end());
        banks.erase(std::unique(banks.begin(), banks.end()), banks.end());
        return banks;
    }
    for (uint32_t base = 0x100000; base < program.size() && base <= 0x800000; base += 0x100000) {
        banks.push_back(base);
    }
    return banks;
}

bool NeoGeo::CartRead(uint32_t a, uint16_t &value) {
    if (cart == Cart::Mslugx) {
        return MslugxRead(a, value);
    }
    if (cart == Cart::Brezza) {
        if (a < 0x200000 + kBrezzaRam) {
            const uint32_t at = 0x10000 + (a & (kBrezzaRam - 2));
            value = static_cast<uint16_t>(backup[at] << 8 | backup[at + 1]);
            return true;
        }
        if ((a & ~1u) == 0x280000 || (a & ~1u) == 0x2C0000) {
            const int which = (a & 0x40000) != 0 ? 1 : 0;
            InputsRead();
            value = cartPort ? cartPort(*this, which) : which == 0 ? static_cast<uint16_t>(~inputs[1]) : 0;
            return true;
        }
        return false;
    }
    if (cart == Cart::Ct0) {
        // (the chip drives the low byte of every read in 200000-2FFFFF, as the MiSTer core's neogeo.sv has it; the high
        // byte is the program's)
        const uint32_t at = l.bankBase + (a & 0xFFFFE);
        const uint16_t rom = at + 1 < program.size() ? static_cast<uint16_t>(program[at] << 8 | program[at + 1]) : 0xFFFF;
        value = static_cast<uint16_t>((rom & 0xFF00) | Ct0Byte(a));
        return true;
    }
    if (cart == Cart::Pvc) {
        if (a < kPvcRam) {
            return false;
        }
        if (sideRun && a >= kPvcPorts) {
            sideReadUnsure = true; // (a register may not read as it was last written)
        }
        const uint32_t bank = l.bankBase - 0x100000;
        switch (a) {
        case 0x2FFFE2: value = pvc.greenBlue; return true;
        case 0x2FFFE4: value = pvc.shadowRed; return true;
        case 0x2FFFEC: value = pvc.packed; return true;
        case 0x2FFFF0: value = static_cast<uint16_t>((bank & 0xFF) << 8 | 0xA0); return true;
        case 0x2FFFF2: value = static_cast<uint16_t>(bank >> 8); return true;
        default: break;
        }
        const uint8_t *at = &pvc.ram[a - kPvcRam];
        value = static_cast<uint16_t>(at[0] << 8 | at[1]);
        return true;
    }
    if (cart != Cart::Sma) {
        return false;
    }
    // The chip's random number generator as the MiSTer core's neo_sma.sv has it (the reference this port is held to):
    // a 16-bit shift register stepped at EVERY read of 200000-2FFFFF, not only at reads of its two addresses (MAME's
    // and FBNeo's rule, with which Garou's random choices part from the core's at its first one, frame 1130 of the
    // fight run). 2345 at power-on, kept through the watchdog's resets: so it is in step with the core's run over the
    // whole fight run. A read of the generator gives its value before that read's step.
    const uint16_t r = static_cast<uint16_t>(l.smaRandom);
    const uint16_t bit = ((r >> 2) ^ (r >> 3) ^ (r >> 5) ^ (r >> 6) ^ (r >> 7) ^ (r >> 11) ^ (r >> 12) ^ (r >> 15)) & 1;
    if (sideRun) {
        // (the check build's translated code on the side, beside the interpreter's run of the same instructions: the
        // read steps the generator only once, in the interpreter's, and the side run's block is not compared)
        sideReadUnsure = true;
    } else {
        l.smaRandom = static_cast<uint16_t>(r << 1 | bit);
    }
    if (a == 0x2FE446) {
        value = 0x9A37; // (the chip's own word, which the game checks)
        return true;
    }
    // (the generator's two places: Garou's 2FFFCC and 2FFFF0, KOF '99's 2FFFF8 and 2FFFFA, KOF 2000's 2FFFD8 and 2FFFDA;
    // Metal Slug 3's chip has none, as the core's neo_sma.sv has it, though the generator still steps)
    const bool random = sma == Sma::Mslug3  ? false
                        : sma == Sma::Kof99 ? (a == 0x2FFFF8 || a == 0x2FFFFA)
                        : sma == Sma::Kof2000 ? (a == 0x2FFFD8 || a == 0x2FFFDA)
                                              : (a == 0x2FFFCC || a == 0x2FFFF0);
    if (random) {
        value = r;
        return true;
    }
    return false;
}

// Metal Slug X's protection (its PROGEOP board: an Altera EPM7128 PLD answering at 2FFFE0-2FFFEF, the bank at 2FFFF0 as
// on any banked board). What it does is known from the game's checks and MAME's ng_mslugx_prot (its behaviour, not its
// code): a write at 2FFFE0 begins a command, the words written at 2FFFE2 and 2FFFE4 are ORed into it, one at 2FFFEA
// clears it and the chip's count. A read gives a bit of the game's own table at 0DEDD2 (bit 7-n&7 of byte n>>3, n 12
// bits), the game testing that it is the one it looked up itself: command 1 the chip's count's bit, the count then
// stepping on; command FFF (every check in play, ~160 of them) the bit for the game's own count at 10F00A, less one (the
// game steps it before it asks, and moves it on at random besides: the chip learns it from the bus, as the game writes
// it). The MiSTer core has no such chip: its Darksoft-pack program has the checks taken out. Without it the game stops
// at its copy warning
bool NeoGeo::MslugxRead(uint32_t a, uint16_t &value) {
    if (a < 0x2FFFE0 || a >= 0x2FFFF0) {
        return false;
    }
    const auto bit = [this](uint32_t n) -> uint16_t {
        const uint32_t at = 0xDEDD2 + ((n >> 3) & 0xFFF);
        return at < program.size() ? static_cast<uint16_t>((program[at] >> (~n & 7)) & 1) : 0;
    };
    value = 0;
    if (sideRun) {
        // (the check build's translated code on the side, beside the interpreter's run of the same instructions: the
        // count steps only in the interpreter's, and the side run's block, which may have written 10F00A to its list
        // alone, is not compared)
        sideReadUnsure = true;
    }
    if (mslugx.command == 0x0001) {
        value = bit(sideRun ? mslugx.counter : mslugx.counter++);
    } else if (mslugx.command == 0x0FFF) {
        value = bit(static_cast<uint32_t>(ram[0xF00A] << 8 | ram[0xF00B]) - 1u);
    }
    return true;
}

bool NeoGeo::CartWrite(uint32_t a, uint16_t value) {
    if (cart == Cart::Mslugx) {
        if (a < 0x2FFFE0 || a >= 0x2FFFF0) {
            return false;
        }
            switch (a & 0xE) {
        case 0x0: mslugx.command = 0; break;
        case 0x2: case 0x4: mslugx.command |= value; break;
        case 0xA: mslugx.command = 0; mslugx.counter = 0; break;
        default: break;
        }
        return true;
    }
    if (cart == Cart::Pvc) {
        PvcWrite(a, value, true, true);
        return true;
    }
    if (cart == Cart::Brezza) {
        if (a >= 0x200000 + kBrezzaRam) {
            return false;
        }
        const uint32_t at = 0x10000 + (a & (kBrezzaRam - 2));
        const uint8_t bytes[2] = {static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value)};
        for (uint32_t i = 0; i < 2; i++) {
            backupChanged = backupChanged || backup[at + i] != bytes[i];
            backup[at + i] = bytes[i];
        }
        return true;
    }
    if (cart == Cart::Kof98) {
        // KOF '98's overlay, as MAME has it from razoola's findings on the real board: 0090 written to 20AAAA and
        // 000100-000103 read 00C2 00FD; F0 and they read "NEO-" (the BIOS's check of the cartridge's header); anything
        // else (the game writes 00AA too) leaves them as they were. Not undone by the watchdog's reset (MAME's neither).
        // THE MISTER CORE HAS NO OVERLAY: its loader takes KOF '98's program already decrypted (a "prom" file or a
        // .neo) and nothing in the core answers at 20AAAA, so on it 000100 always reads the ROM's words ("NEO-GEO"),
        // the game's check (a flash chip's ID read: AA 55 90 and the words C2 FD looked for, before a match's first round, the
        // routine it builds at 10FC00) fails and 10E6CA holds FF where the board holds 0. What the game does with that
        // later (02B540: a change to the game's state at one point of play, its guard against copies) is the same on any
        // board without the chip. The port does as the cartridge: the overlay is on. overlayOff (neogecomp-headless
        // --no-overlay) does as the core, for the comparisons with it
        if ((a & ~1u) != 0x20AAAA) {
            return false;
        }
        if (!overlayOff && (value == 0x0090 || value == 0x00F0)) {
            l.overlay = value == 0x0090 ? 1 : 2;
            CartOverlay();
        }
        return true;
    }
    if (cart != Cart::Sma) {
        return false;
    }
    // (the bank's register: Garou's 2FFFC0, KOF '99's 2FFFF0, KOF 2000's 2FFFEC, Metal Slug 3's 2FFFE4)
    const uint32_t bankAt = sma == Sma::Kof99     ? 0x2FFFF0
                            : sma == Sma::Kof2000 ? 0x2FFFEC
                            : sma == Sma::Mslug3  ? 0x2FFFE4
                                                  : 0x2FFFC0;
    if ((a & ~1u) == bankAt) {
        l.bankBase = SmaBank(value);
        return true;
    }
    return false;
}

void NeoGeo::CartOverlay() {
    if (pvcByte) {
        // (MAME's prot_kof2k3bl.cpp, overlay_r: the low byte of the word at 058196)
        program[kPvcByte] = pvc.ram[0x1FF3];
        return;
    }
    if (cart != Cart::Kof98 || program.size() < 0x104) {
        return;
    }
    static constexpr uint16_t kWords[3][2] = {{0, 0}, {0x00C2, 0x00FD}, {0x4E45, 0x4F2D}};
    for (int i = 0; i < 2; i++) {
        Spw(program, 0x100 / 2 + i, l.overlay ? kWords[l.overlay][i] : overlaidRom[i]);
    }
}

} // namespace neogecomp


namespace neogecomp {

// The PRO-CT0 security chip (Fatal Fury 2's and Super Sidekicks' cartridges), as the MiSTer core's neogeo.sv has it (the
// reference this port is held to): the sprite shifter ZMC2 (rtl/video/zmc2_dot.v, by Kyuusaku) fed by the 68000's writes
// at the port, 200000-2FFFFF, and answering its reads. Each write's low byte strobe either loads a 32-bit register from
// the address and data lines (interleaved: address bits 19-4, then the data bits) when address bit 1 is set, or shifts it
// by two bits (address bit 3 clear: right; set: left, a pair of bits in each byte). A read gives eight of its bits, which
// ones by address bits 2 and 3 (the chip's EVEN and H). What the game does with it is a check it makes at the start of a
// frame: write 1111 at 211112, then read 236001 four times, each followed by a write of 20 to it (the bytes FF 00 00 00).
void NeoGeo::Ct0Write(uint32_t a, uint16_t value) {
    const auto bit = [](uint32_t v, int n) -> uint32_t { return v >> n & 1; };
    if (a & 2) {
        uint32_t r = 0;
        const int addr[16] = {19, 15, 18, 14, 17, 13, 16, 12, 11, 7, 10, 6, 9, 5, 8, 4};
        const int data[16] = {15, 11, 14, 10, 13, 9, 12, 8, 7, 3, 6, 2, 5, 1, 4, 0};
        for (int i = 0; i < 16; i++) {
            r = r << 1 | bit(a, addr[i]);
        }
        for (int i = 0; i < 16; i++) {
            r = r << 1 | bit(value, data[i]);
        }
        ct0.shift = r;
    } else if (a & 8) {
        const uint32_t s = ct0.shift;
        ct0.shift = (s << 2 & 0xFCFCFCFC) | 0; // (each byte moves two bits towards the top, the new ones 0)
    } else {
        ct0.shift = (ct0.shift >> 2) & 0x3F3F3F3F;
    }
}

uint8_t NeoGeo::Ct0Byte(uint32_t a) const {
    const uint32_t s = ct0.shift;
    const auto bit = [s](int n) -> uint32_t { return s >> n & 1; };
    // {GBD, GAD}: eight bits of the register by address bits 2 (EVEN) and 3 (H)
    int g[8];
    switch ((a >> 2 & 1) << 1 | (a >> 3 & 1)) {
    case 3: { const int v[8] = {31, 23, 15, 7, 30, 22, 14, 6}; std::copy(v, v + 8, g); break; }
    case 2: { const int v[8] = {24, 16, 8, 0, 25, 17, 9, 1}; std::copy(v, v + 8, g); break; }
    case 1: { const int v[8] = {30, 22, 14, 6, 31, 23, 15, 7}; std::copy(v, v + 8, g); break; }
    default: { const int v[8] = {25, 17, 9, 1, 24, 16, 8, 0}; std::copy(v, v + 8, g); break; }
    }
    // (GBD is g[0..3] from its top bit, GAD g[4..7]; the byte is GBD[1], GBD[0], GBD[3], GBD[2], GAD[1], GAD[0], GAD[3], GAD[2])
    const int gbd[4] = {bit(g[3]) ? 1 : 0, bit(g[2]) ? 1 : 0, bit(g[1]) ? 1 : 0, bit(g[0]) ? 1 : 0}; // (index = bit number)
    const int gad[4] = {bit(g[7]) ? 1 : 0, bit(g[6]) ? 1 : 0, bit(g[5]) ? 1 : 0, bit(g[4]) ? 1 : 0};
    return static_cast<uint8_t>(gbd[1] << 7 | gbd[0] << 6 | gbd[3] << 5 | gbd[2] << 4 | gad[1] << 3 | gad[0] << 2 | gad[3] << 1 | gad[2]);
}

} // namespace neogecomp
