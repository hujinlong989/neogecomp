// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "native68k.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// Both games test the distance between the outside edges of the players,
// then split the excess around the camera centre. The stage limits are separate.
inline bool BreakersDistance(M68K &c) {
    if (WideArena(static_cast<Board &>(c.bus))) {
        c.d[1] -= 2 * NeoVideo::kMargin;
    }
    return false;
}

inline bool BreakersHalfWidth(M68K &c) {
    if (WideArena(static_cast<Board &>(c.bus))) {
        c.d[0] += 2 * NeoVideo::kMargin;
    }
    return false;
}

// A column has screen X in D0 in 1/128 pixels. The sprite writer tests
// its left edge before advancing and its right edge after advancing. Keep
// the original coordinates and extend only the two visibility tests.
inline bool BreakersRight(M68K &c) {
    if (c.d[0] >= 320 * 128 && c.d[0] < (320 + NeoVideo::kMargin) * 128 && WideShown(static_cast<Board &>(c.bus))) {
        c.flagN = !c.flagV; // BLT
    }
    return false;
}

inline bool BreakersLeft(M68K &c) {
    const int32_t x = static_cast<int32_t>(c.d[0]);
    if (x <= 0 && x > -NeoVideo::kMargin * 128 && WideShown(static_cast<Board &>(c.bus))) {
        c.flagN = c.flagV; // BGT
        c.flagZ = false;
    }
    return false;
}

inline void BreakersStage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    const int left = Word(b, 0x103A3E) - Word(b, 0x103A2A);
    const int right = Word(b, 0x103A40) - Word(b, 0x103A2A);
    if (right - left >= NeoVideo::kWideWidth) {
        video.viewLeft = std::clamp(std::clamp(-NeoVideo::kMargin, left, right - NeoVideo::kWideWidth),
                                    -2 * NeoVideo::kMargin, 0);
    }
    std::fill_n(video.sceneOffset, 381, 0);
    video.shiftedScene = false;
    // The floor and the two slower planes retain their entire tile lists.
    // Take the position from the live chain so fractional scrolling lines up.
    for (uint32_t p = 0x103B0A; p <= 0x103B4A; p += 32) {
        const int first = Word(b, p + 10), count = Word(b, p + 12);
        if (first < 1 || count < 20 || count > 64 || first + count > 381) {
            continue;
        }
        for (int i = 0; i < count; ++i) {
            const int n = first + i;
            if ((v[0x8200 + n] & 127) != Word(b, p + 22) || v[0x8000 + n] != 0xfff) {
                continue;
            }
            const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
            const int origin = x - i * 16;
            const int shift = count * 16 < NeoVideo::kWideWidth ? 0 :
                std::clamp(origin, video.viewLeft + NeoVideo::kWideWidth - count * 16, video.viewLeft) - origin;
            video.sceneOffset[n] = shift;
            video.shiftedScene |= shift != 0;
            for (int j = 0; j < count; ++j) {
                const int px = origin + j * 16;
                if ((px >= 0 && px + 16 <= NeoVideo::kWidth) || px + shift + 16 <= video.viewLeft ||
                    px + shift >= video.viewLeft + NeoVideo::kWideWidth) {
                    continue;
                }
                auto &col = video.extra.emplace_back();
                col.anchor = n;
                col.x = px + shift;
                std::copy_n(&v[(first + j) * 64], 64, col.words);
            }
            break;
        }
    }
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
