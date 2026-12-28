// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#include "romset.h"
#include "romset_source.h"

#include "../machine/neogeo.h"

#include <zlib.h>

#include <algorithm>
#include <dirent.h>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>
#include <sys/stat.h>

namespace neogecomp {

using namespace romset;

namespace {
    std::string Trim(const std::string &s) {
        const size_t a = s.find_first_not_of(" \t\r");
        if (a == std::string::npos) {
            return {};
        }
        return s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
    }

} // namespace

void ParseGameConfig(const std::string &text, GameConfig &config) {
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        config[Trim(line.substr(0, eq))] = Trim(line.substr(eq + 1));
    }
}

bool ReadGameConfig(const std::string &path, GameConfig &config, std::string &error) {
    std::ifstream in(path);
    if (!in) {
        error = "cannot read " + path;
        return false;
    }
    std::stringstream text;
    text << in.rdbuf();
    ParseGameConfig(text.str(), config);
    return true;
}

namespace {
    // Where each file of each set loads (vornoff's Neo Geo Launcher's table, from MAME's neogeo.cpp): region 0 the
    // program (16-bit words held low byte first), 1 the sprites (two files a pair, byte by byte), 2 and 3 the ADPCM-A and
    // -B samples, 4 the program loaded a byte to each word
    struct CartLoad {
        const char *file;
        uint8_t region;
        uint32_t src, dst, len, crc;
    };
    struct CartLayout {
        const char *name;
        uint32_t size[4];
        int first, count;
    };
#include "../third_party/neogeo-launcher/cart_layouts.inc"

    // The SHA-1 of every file the games' sets are read from, by its CRC-32 (made by tools/romdat.py with dat/neogecomp.dat): a
    // file with the CRC-32 and other contents is a patched one. A hack's file with the CRC-32 of the original's is not here:
    // game.cfg has its SHA-1 beside its CRC-32
    struct RomSha1 {
        uint32_t crc;
        const char *sha1;
    };
    constexpr RomSha1 kRomSha1[] = {
#include "rom_sha1.inc"
    };
    std::string KnownSha1(uint32_t crc) {
        const RomSha1 *end = std::end(kRomSha1);
        const RomSha1 *at = std::lower_bound(std::begin(kRomSha1), end, crc, [](const RomSha1 &r, uint32_t c) { return r.crc < c; });
        return at != end && at->crc == crc ? at->sha1 : std::string();
    }

    const CartLayout *FindLayout(const std::string &set) {
        for (const CartLayout &layout : cart_layouts) {
            if (set == layout.name) {
                return &layout;
            }
        }
        return nullptr;
    }

    // game.cfg's `rom_layout`: "region:place:file:crc" for each file, or with ":from:length" after it for a part of one, the
    // numbers in hex. The regions: p the program, c the sprites (a pair's second file at an odd place), a and b the samples
    template <typename Add> bool ParseLayout(const std::string &text, Add add) {
        std::istringstream list(text);
        std::string one;
        while (list >> one) {
            std::vector<std::string> part;
            std::istringstream in(one);
            for (std::string p; std::getline(in, p, ':');) {
                part.push_back(p);
            }
            const size_t region = part.empty() || part[0].size() != 1 ? std::string::npos : std::string("pcab").find(part[0]);
            if (region == std::string::npos || (part.size() != 4 && part.size() != 6)) {
                return false;
            }
            const auto hex = [&](size_t i) { return static_cast<uint32_t>(std::strtoul(part[i].c_str(), nullptr, 16)); };
            const bool some = part.size() == 6;
            add(part[2], static_cast<uint32_t>(region), some ? hex(4) : 0, hex(1), some ? hex(5) : 0, hex(3), Sha1In(part[3]));
        }
        return true;
    }

    // The board's own ROMs, from MAME's neogeo set (every game's parent): the MVS BIOS (Asia/Europe version 6, one slot:
    // the one FBNeo and Fightcade start with), the board's fix tiles and sound driver, and the sprites' zoom table
    struct BoardRom {
        const char *name;
        uint32_t crc, size;
    };
    constexpr BoardRom kBios{"sp-s2.sp1", 0x9036d879, 0x20000};
    // Optional AES (home console) BIOS ROMs from MAME's neogeo set (Export English preferred, then Japan; or a 128 KB aes.rom)
    constexpr BoardRom kAesBiosExport{"neo-epo.bin", 0xd27a71f1, 0x20000};
    constexpr BoardRom kAesBiosJapan{"neo-po.bin", 0x16d0c132, 0x20000};
    constexpr BoardRom kBoardFix{"sfix.sfix", 0xc2ea0cfd, 0x20000};
    constexpr BoardRom kBoardSound{"sm1.sm1", 0x94416d67, 0x20000};
    constexpr BoardRom kZoom{"000-lo.lo", 0x5a86cff2, 0x20000};
} // namespace

bool LoadSet(const std::string &where, const GameConfig &config, NeoGeo &board, std::string &error, SetLacks *lacks) {
    auto value = [&](const char *key) {
        const auto it = config.find(key);
        return it == config.end() ? std::string() : it->second;
    };
    const std::string set = value("rom_set");
    // (a hack's set loads as the game it is made from does, game.cfg's `rom_base`, with the files it changed in their places)
    // (or it says itself where each of its files loads, `rom_layout`: a set that is in no table and is not another's with
    // files changed)
    struct Load {
        std::string file;
        uint32_t region, src, dst, len, crc; // (len 0: the whole file)
        std::string sha1; // (empty: the one known for its CRC-32)
    };
    std::vector<Load> loads;
    uint32_t sizes[4] = {};
    if (!value("rom_layout").empty()) {
        if (!ParseLayout(value("rom_layout"), [&](const std::string &file, uint32_t region, uint32_t src, uint32_t dst, uint32_t len, uint32_t crc, const std::string &sha1) {
                loads.push_back({file, region, src, dst, len, crc, sha1});
            })) {
            error = "game.cfg's rom_layout is not region:place:file:crc[:from:length] ...";
            return false;
        }
    } else {
        const CartLayout *layout = FindLayout(value("rom_base").empty() ? set : value("rom_base"));
        if (!layout) {
            error = "this build does not know how the " + set + " set loads";
            return false;
        }
        std::copy(layout->size, layout->size + 4, sizes);
        for (int i = 0; i < layout->count; i++) {
            const CartLoad &e = cart_loads[layout->first + i];
            loads.push_back({e.file, e.region, e.src, e.dst, e.len, e.crc, {}});
        }
    }
    const std::string parents = value("rom_parent").empty() ? "neogeo" : value("rom_parent");
    // game.cfg's `rom_changed`: "basefile:crc=file:crc" for each of the base game's files the hack's set has its own of
    struct Changed {
        uint32_t from, crc;
        std::string name, sha1;
    };
    std::vector<Changed> changed;
    {
        std::istringstream list(value("rom_changed"));
        std::string one, from, fromSha1;
        while (list >> one) {
            const size_t eq = one.find('=');
            Changed c;
            if (eq == std::string::npos || !ParseFile(one.substr(0, eq), from, c.from, fromSha1) || !ParseFile(one.substr(eq + 1), c.name, c.crc, c.sha1)) {
                error = "game.cfg's rom_changed is not file:crc=file:crc: " + one;
                return false;
            }
            changed.push_back(std::move(c));
        }
    }
    const std::vector<std::string> places = Places(where, set, parents);
    std::string missing, first, alteredFile;
    for (const std::string &place : places) {
        Source source;
        if (!source.Open(place)) {
            continue;
        }
        source.OpenParents(place, where, parents);
        if (first.empty()) {
            first = missing;
        }
        missing.clear();
        // The cartridge's program, sprites and samples, each file where MAME loads it
        board.program.assign(sizes[0], 0);
        board.sprites.assign(sizes[1], 0);
        board.adpcmA.assign(sizes[2], 0);
        board.adpcmB.assign(sizes[3], 0);
        std::vector<uint8_t> data;
        // (a file by its CRC-32 and its SHA-1: game.cfg's, or the one known for that CRC-32)
        auto find = [&](const std::string &name, uint32_t crc, const std::string &sha1, std::vector<uint8_t> &into) {
            bool altered = false;
            if (source.FindAny(crc, into, sha1.empty() ? KnownSha1(crc) : sha1, &altered)) {
                return true;
            }
            if (altered && alteredFile.empty()) {
                alteredFile = name;
            }
            return false;
        };
        for (Load e : loads) {
            std::string name = e.file;
            uint32_t crc = e.crc;
            for (const Changed &c : changed) {
                if (c.from == e.crc) {
                    name = c.name;
                    crc = c.crc;
                    e.sha1 = c.sha1;
                }
            }
            if (!find(name, crc, e.sha1, data) || e.src + e.len > data.size()) {
                missing = name;
                break;
            }
            if (e.len == 0) {
                e.len = static_cast<uint32_t>(data.size()) - e.src;
            }
            if (!value("rom_layout").empty()) {
                // (game.cfg's own layout: each region is as long as its files reach)
                std::vector<uint8_t> &into = e.region == 0 ? board.program : e.region == 1 ? board.sprites : e.region == 2 ? board.adpcmA : board.adpcmB;
                const size_t end = e.region == 1 ? (e.dst & ~1u) + 2 * static_cast<size_t>(e.len) : e.dst + static_cast<size_t>(e.len);
                if (into.size() < end) {
                    into.resize(end, 0);
                }
            }
            const uint8_t *d = data.data() + e.src;
            switch (e.region) {
            case 0:
                for (uint32_t k = 0; k < e.len && e.dst + (k ^ 1) < board.program.size(); k++) {
                    board.program[e.dst + (k ^ 1)] = d[k];
                }
                break;
            case 4:
                for (uint32_t k = 0; k < e.len; k++) {
                    const size_t at = e.dst + ((k >> 1) << 2) + ((k & 1) ^ 1);
                    if (at < board.program.size()) {
                        board.program[at] = d[k];
                    }
                }
                break;
            case 1:
                for (uint32_t k = 0; k < e.len; k++) {
                    const size_t at = (e.dst & ~1u) + 2 * static_cast<size_t>(k) + (e.dst & 1);
                    if (at < board.sprites.size()) {
                        board.sprites[at] = d[k];
                    }
                }
                break;
            case 2:
                if (e.dst + e.len <= board.adpcmA.size()) {
                    std::memcpy(board.adpcmA.data() + e.dst, d, e.len);
                }
                break;
            case 3:
                if (e.dst + e.len <= board.adpcmB.size()) {
                    std::memcpy(board.adpcmB.data() + e.dst, d, e.len);
                }
                break;
            default: break;
            }
        }
        if (!missing.empty()) {
            continue;
        }
        // The fix layer's tiles and the sound driver (game.cfg's `fix` and `sound_program`: file:crc)
        auto one = [&](const char *key, std::vector<uint8_t> &into) {
            std::string name, sha1;
            uint32_t crc = 0;
            if (!ParseFile(value(key), name, crc, sha1) || !find(name, crc, sha1, into)) {
                missing = name.empty() ? key : name;
                return false;
            }
            return true;
        };
        board.fix.clear();
        if (!value("fix").empty() && !one("fix", board.fix)) {
            continue;
        }
        if (!one("sound_program", board.m1)) {
            continue;
        }
        auto boardRom = [&](const BoardRom &rom, std::vector<uint8_t> &into) {
            if (!find(rom.name, rom.crc, {}, into) || into.size() < rom.size) {
                missing = rom.name;
                return false;
            }
            return true;
        };
        // (a cabinet with a BIOS of its own, for its controls: game.cfg's `bios`)
        if (!(value("bios").empty() ? boardRom(kBios, board.mvsBios) : one("bios", board.mvsBios)) || !boardRom(kBoardFix, board.boardFix) || !boardRom(kBoardSound, board.boardM1)) {
            continue;
        }
        SwapWords(board.mvsBios.data(), board.mvsBios.size());
        // Optional AES (home console) BIOS: Export (neo-epo.bin), Japan (neo-po.bin), or a 128 KB aes.rom by name
        board.aesBios.clear();
        if (source.FindAny(kAesBiosExport.crc, board.aesBios) && board.aesBios.size() >= kAesBiosExport.size) {
            board.aesBios.resize(kAesBiosExport.size);
            SwapWords(board.aesBios.data(), board.aesBios.size());
        } else if (source.FindAny(kAesBiosJapan.crc, board.aesBios) && board.aesBios.size() >= kAesBiosJapan.size) {
            board.aesBios.resize(kAesBiosJapan.size);
            SwapWords(board.aesBios.data(), board.aesBios.size());
        } else if (source.FindByName("aes.rom", kBios.size, board.aesBios)) {
            SwapWords(board.aesBios.data(), board.aesBios.size());
        } else {
            board.aesBios.clear();
        }
        std::vector<uint8_t> zoom;
        if (!boardRom(kZoom, zoom)) {
            continue;
        }
        std::memcpy(board.video.zoomY, zoom.data(), sizeof board.video.zoomY);
        // (a cartridge with its own chips: game.cfg's `cart`, its decryption done here, once)
        if (!board.Protect(value("cart"), value("sprite_check"), value("sample_check"))) {
            error = "the " + set + " set: its cartridge (" + value("cart") + ") is not one neogecomp knows, or its sprites are not the ones expected";
            return false;
        }
        board.portWait = static_cast<uint8_t>(std::atoi(value("port_wait").c_str()));
        board.romWait = static_cast<uint8_t>(std::atoi(value("rom_wait").c_str()));
        board.trackball = value("trackball") == "1";
        board.setName = set;
        board.Reset();
        return true;
    }
    missing = first.empty() ? missing : first;
    // (a set patched, with the original's CRC-32s kept: say so, as every other program's check of it finds nothing wrong)
    if (!alteredFile.empty() && missing == alteredFile) {
        if (lacks) {
            lacks->file = missing;
            lacks->altered = true;
        }
        error = "the " + set + " set in " + where + " is not the one this game needs: its " + missing +
                " has the checksum expected (CRC-32) but other contents, as " +
                (value("mod_of").empty() ? "a patched set's has. Use the original set here; a hack or translation Neogecomp has is a game of its own in the list"
                                         : "the original's has, or another version's of the patch") + ".";
        return false;
    }
    if (lacks) {
        // (the board's files are looked for once all the game's own are found)
        lacks->file = missing;
        lacks->board = missing == kBios.name || missing == kBoardFix.name || missing == kBoardSound.name || missing == kZoom.name;
    }
    error = missing.empty() ? "no " + set + " set in " + where : "the " + set + " set in " + where + " has no " + missing + " with the checksum expected" + ParentsNeeded(parents);
    return false;
}

} // namespace neogecomp
