// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The widescreen scenery of games that load the whole of a stage's plane into the sprites as the round begins, one sprite
// a column, and then show only the columns on the screen: one chain, begun at the first of them.
#pragma once

#include "one_game.h"
#include "fight.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// What the planes reach, across the board's picture
struct Reach {
    int left = -10000, right = 10000;
};

// A plane of `count` columns from sprite `first`: the columns the game hides are drawn beside those it shows
inline void LoadedPlane(Board &b, int first, int count, Reach &reach) {
    if (first < 1 || count < 1 || first + count > 381) {
        return;
    }
    const auto &vram = b.video.s.vram;
    for (int n = first; n < first + count; n++) {
        const int scb3 = vram[0x8200 + n];
        if (!(scb3 & 63) || (scb3 & 64)) {
            continue;
        }
        int x = vram[0x8400 + n] >> 7;
        x -= x >= NeoVideo::kWidth ? 512 : 0;
        x -= 16 * (n - first);
        b.video.layers.push_back({first, count, x, (512 - (scb3 >> 7)) & 511, scb3 & 63, 256, vram[0x8000 + n] & 0xFF});
        if (16 * count >= NeoVideo::kWideWidth) {
            reach.left = std::max(reach.left, x);
            reach.right = std::min(reach.right, x + 16 * count);
        }
        return;
    }
}

// The view in the middle, or as far to a side as keeps it within the planes
inline void ViewWithin(Board &b, const Reach &reach) {
    if (reach.right - reach.left >= NeoVideo::kWideWidth) {
        b.video.viewLeft = std::clamp(-NeoVideo::kMargin, reach.left, reach.right - NeoVideo::kWideWidth);
    }
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
