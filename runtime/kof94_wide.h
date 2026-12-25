// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "native68k.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// Both '94 editions use the same 43..277 test and separate stores for
// walking and forced movement. Leave the physical ends of the map intact.
inline int Kof94Room(const Board &b, bool right) {
    const int x = Word(b, 0x10904C);
    return std::clamp(right ? Word(b, 0x10CFFC) - x : x - Word(b, 0x10D008), 0, NeoVideo::kMargin);
}

inline bool Kof94Range(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        const int left = Kof94Room(b, false);
        c.d[1] -= left;
        c.d[2] += left + Kof94Room(b, true);
    }
    return false;
}

inline bool Kof94Limit(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        const bool right = static_cast<int16_t>(c.d[1]) > 160;
        c.d[0] += Kof94Room(b, right) * (right ? 65536 : -65536);
    }
    return false;
}

inline void Kof94Stage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    const auto &rom = b.program;
    video.viewLeft = -NeoVideo::kMargin + Kof94Room(b, true) - Kof94Room(b, false);
    std::fill_n(video.sceneOffset, 381, 0);
    for (int n = 1; n < 381; ++n) {
        const int x = v[0x8400 + n] >> 7;
        const int y = (512 - (v[0x8200 + n] >> 7)) & 511;
        if ((y == 24 && (x == 8 || x == 280)) ||
            (y == 56 && (x == 16 || x == 32 || x == 272 || x == 288))) {
            video.sceneOffset[n] = video.viewLeft + NeoVideo::kMargin;
        }
    }

    // Unlike later KOFs the 32-column ring is only refreshed on screen.
    // Follow the game's page lookup at 199A for the missing columns.
    auto pointer = [&](uint32_t p) {
        return static_cast<uint32_t>(Word(b, p) & 255) << 16 | (Word(b, p + 2) & 65535);
    };
    for (uint32_t p = 0x10907C; p < 0x10947C; p += 256) {
        const int first = Word(b, p + 0x6A);
        const uint32_t map = pointer(p + 0x74), bank = pointer(p + 0x80);
        if (first < 1 || first + 32 > 381 || !map || map + 2 > rom.size() || bank < 0x200000 || bank >= 0x300000) {
            continue;
        }
        const int nx = rom[map], ny = rom[map + 1];
        if (!nx || !ny || map + 2 + nx * ny > rom.size()) {
            continue;
        }
        const int scroll = Word(b, p + 0x18), top = Word(b, p + 0x1C) / 16;
        for (int n = first; n < first + 32; ++n) {
            const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
            if (x <= -16 || x > 0 || !(v[0x8200 + n] & 63) || (v[0x8200 + n] & 64)) {
                continue;
            }
            for (int px = x - 96; px < video.viewLeft + NeoVideo::kWideWidth; px += 16) {
                if (px + 16 <= video.viewLeft || (px >= x && px < 320) || scroll + px < 0 || scroll + px >= nx * 256) {
                    continue;
                }
                const int tx = (scroll + px) / 16;
                auto &col = video.extra.emplace_back();
                col.anchor = n;
                col.x = px;
                for (int y = std::max(0, top - 2); y < std::min(ny * 16, top + 16); ++y) {
                    const int page = rom[map + 2 + y / 16 * nx + tx / 16];
                    const uint32_t at = bank - 0x100000 + page * 1024 + (tx & 15) * 64 + (y & 15) * 4;
                    if (at + 4 <= rom.size()) {
                        col.words[2 * (y & 31)] = rom[at] << 8 | rom[at + 1];
                        col.words[2 * (y & 31) + 1] = rom[at + 2] << 8 | rom[at + 3];
                    }
                }
            }
            break;
        }
    }
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
