// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The bootleg cartridges (SVC Chaos Plus and Super Plus, King of Gladiator, The King of Fighters 2004 Ultra Plus and
// 2002 Magic Plus II): their makers wired the ROMs' address and data lines out of order in place of SNK's chips, and some
// have a chip that lays a few words over the program. Undone at load from the player's own set.
//
// What each does is as MAME's src/devices/bus/neogeo/prot_misc.cpp and prot_kof2k3bl.cpp have it (BSD-3-Clause;
// copyright-holders: S. Smith, David Haywood, Fabio Priuli), written anew. The MiSTer core has none of this: its sets are
// already put in order.
#include "neogeo_bootleg.h"

#include <algorithm>
#include <cstring>

namespace neogecomp::bootleg {

namespace {
    using Bytes = std::vector<uint8_t>;
    constexpr uint32_t kMeg = 0x100000;

    // The word of `size` bytes' address with the bits named, from its highest to its lowest
    template <size_t N> uint32_t Lines(uint32_t v, const int (&bits)[N]) {
        uint32_t r = 0;
        for (const int b : bits) {
            r = r << 1 | (v >> b & 1);
        }
        return r;
    }
    void Put(Bytes &p, uint32_t at, uint16_t word) {
        p[at] = static_cast<uint8_t>(word >> 8);
        p[at + 1] = static_cast<uint8_t>(word);
    }
    uint16_t Get(const Bytes &p, uint32_t at) {
        return static_cast<uint16_t>(p[at] << 8 | p[at + 1]);
    }

    // SVC Chaos Plus: six 1 MB parts, each with address lines 1-3 and 17-19 changed over and six of them turned, the
    // last part the program's first megabyte
    bool SvcPlus(Bytes &p) {
        if (p.size() < 6 * kMeg) {
            return false;
        }
        static constexpr int kLines[20] = {1, 2, 3, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 17, 18, 19, 0};
        const Bytes from = p;
        for (uint32_t part = 0; part < 6; part++) {
            const uint32_t to = part == 5 ? 0 : (part + 1) * kMeg;
            for (uint32_t i = 0; i < kMeg; i++) {
                p[to + i] = from[part * kMeg + (Lines(i, kLines) ^ 0x0E000E)];
            }
        }
        Put(p, 0x0F8016, 0x33C1); // (the chip's)
        return true;
    }
    // SVC Chaos Super Plus: the address lines within each 64 KB out of order, and the 1 MB parts
    bool SvcSuperPlus(Bytes &p) {
        if (p.size() < 8 * kMeg) {
            return false;
        }
        static constexpr int kLines[16] = {1, 9, 10, 12, 11, 13, 14, 5, 4, 2, 8, 7, 3, 6, 15, 0};
        const Bytes from = p;
        static constexpr uint32_t kParts[8] = {6, 7, 1, 2, 3, 4, 5, 0};
        for (uint32_t i = 0; i < 8 * kMeg; i++) {
            p[i] = from[kParts[i / kMeg] * kMeg + (i & 0xF0000) + Lines(i & 0xFFFF, kLines)];
        }
        // (the chip's: they turn the Super Plus's own changes on, and its bosses' icons)
        Put(p, 0x009E90, 0x000F);
        Put(p, 0x009E92, 0xC9C0);
        Put(p, 0x00A10C, 0x4EB9);
        Put(p, 0x00A10E, 0x000E);
        Put(p, 0x00A110, 0x9750);
        return true;
    }
    // King of Gladiator: the first megabyte's 128 KB parts out of order, 16 KB of the maker's own code at 090000 whose
    // calls and addresses the chip puts right, and the jumper that picks the title's language read at 0FFFFE (English)
    bool Gladiator(Bytes &p) {
        if (p.size() < 6 * kMeg) {
            return false;
        }
        static constexpr uint32_t kPart = 0x20000;
        static constexpr uint32_t kParts[8] = {3, 8, 7, 12, 1, 10, 6, 13};
        const Bytes from(p.begin(), p.begin() + 2 * kMeg);
        for (uint32_t i = 0; i < 8; i++) {
            std::memcpy(&p[i * kPart], &from[kParts[i] * kPart], kPart);
        }
        for (const uint32_t at : {0x7A6u, 0x7C6u, 0x7E6u}) {
            std::memcpy(&p[at], &from[0x040000 + at], 6);
            Put(p, at + 2, 0x0009);
        }
        std::memcpy(&p[0x090000], &from[0x040000], 0x4000);
        std::memmove(&p[kMeg], &p[2 * kMeg], 4 * kMeg);
        p.resize(5 * kMeg);
        for (uint32_t i = 0x090000; i < 0x094000; i += 2) {
            const uint16_t word = Get(p, i);
            if (((word & 0xFFBF) == 0x4EB9 || word == 0x43F9) && Get(p, i + 2) == 0) {
                Put(p, i + 2, 0x0009); // (JSR, JMP and LEA to its own code)
            } else if (word == 0x4EB8) {
                // (JSR to 16 bits of an address is made a BSR to the same place)
                const uint16_t to = Get(p, i + 2);
                Put(p, i, 0x6100);
                Put(p, i + 2, static_cast<uint16_t>(to - ((i + 2) & 0xFFFF)));
            }
        }
        Put(p, 0x0924AC, 0x0009);
        Put(p, 0x09251C, 0x0009);
        Put(p, 0x0FFFFE, 0xFF01);
        return true;
    }
    // The King of Fighters 2004 Ultra Plus: the first megabyte is the file's last, and 8 KB at 0FE000 is from the banks,
    // two of its address lines changed over
    bool UltraPlus(Bytes &p) {
        if (p.size() < 8 * kMeg) {
            return false;
        }
        static constexpr int kLines[8] = {7, 6, 0, 4, 3, 2, 1, 5};
        std::memmove(&p[kMeg], &p[0], 6 * kMeg);
        std::memcpy(&p[0], &p[7 * kMeg], kMeg);
        for (uint32_t i = 0; i < 0x1000; i++) {
            Put(p, 0x0FE000 + i * 2, Get(p, 0x0D0610 + ((i & 0xFF00) + Lines(i & 0xFF, kLines)) * 2));
        }
        return true;
    }
    // The King of Fighters 2002 Magic Plus II: the first megabyte's 256 KB parts, from the file's second, out of order
    bool MagicPlus2(Bytes &p) {
        if (p.size() < 6 * kMeg) {
            return false;
        }
        const Bytes from(p.begin(), p.begin() + 2 * kMeg);
        std::memcpy(&p[0x000000], &from[0x1C0000], 0x40000);
        std::memcpy(&p[0x040000], &from[0x140000], 0x80000);
        std::memcpy(&p[0x0C0000], &from[0x100000], 0x40000);
        std::memmove(&p[kMeg], &p[2 * kMeg], 4 * kMeg);
        p.resize(5 * kMeg);
        return true;
    }
} // namespace

bool Program(const std::string &kind, Bytes &p) {
    const bool done = kind == "svcplus"    ? SvcPlus(p)
                      : kind == "svcsplus" ? SvcSuperPlus(p)
                      : kind == "kog"      ? Gladiator(p)
                      : kind == "kf2k3upl" ? UltraPlus(p)
                      : kind == "kf2k2mp2" ? MagicPlus2(p)
                                           : false;
    return done && std::memcmp(&p[0x100], "NEO-GEO", 7) == 0; // (every cartridge's header)
}

void FixHalves(Bytes &fix) {
    for (size_t i = 0; i + 16 <= fix.size(); i += 16) {
        std::swap_ranges(&fix[i], &fix[i] + 8, &fix[i] + 8);
    }
}
void FixBits(Bytes &fix) {
    for (uint8_t &b : fix) {
        b = static_cast<uint8_t>((b & 0xDE) | (b & 1) << 5 | (b >> 5 & 1));
    }
}
void SpriteHalves(Bytes &sprites) {
    for (size_t i = 0; i + 0x80 <= sprites.size(); i += 0x80) {
        std::swap_ranges(&sprites[i], &sprites[i] + 0x40, &sprites[i] + 0x40);
    }
}
void SpriteTiles(Bytes &sprites) {
    // (the four low lines of a tile's number, in one of six orders, chosen by the next four)
    static constexpr uint8_t kOrder[16] = {0, 1, 0, 1, 2, 3, 2, 3, 3, 4, 3, 4, 4, 5, 4, 5};
    static constexpr int kLines[6][4] = {{2, 1, 0, 3}, {1, 0, 3, 2}, {0, 3, 2, 1}, {3, 2, 1, 0}, {0, 1, 2, 3}, {1, 2, 0, 3}};
    constexpr size_t kTile = 0x80;
    uint8_t from[16 * kTile];
    for (size_t row = 0; row + sizeof from <= sprites.size(); row += sizeof from) {
        std::memcpy(from, &sprites[row], sizeof from);
        const int *lines = kLines[kOrder[row / kTile >> 8 & 15]];
        for (uint32_t t = 0; t < 16; t++) {
            const uint32_t at = (t >> lines[0] & 1) << 3 | (t >> lines[1] & 1) << 2 | (t >> lines[2] & 1) << 1 | (t >> lines[3] & 1);
            std::memcpy(&sprites[row + t * kTile], from + at * kTile, kTile);
        }
    }
}
void SwapBytes(Bytes &data) {
    for (size_t i = 0; i + 2 <= data.size(); i += 2) {
        std::swap(data[i], data[i + 1]);
    }
}
void SoundHalves(Bytes &m1) {
    if (m1.size() >= 0x20000) {
        std::swap_ranges(m1.begin(), m1.begin() + 0x10000, m1.begin() + 0x10000);
    }
}

} // namespace neogecomp::bootleg
