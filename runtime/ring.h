// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Widescreen for games whose scenery is planes of 32 sprites side by side, 512 pixels round, a column of tiles written from
// the game's map as it comes to the board's picture: the columns past the board's edges are made here from the same map.
// The picture only: work RAM and video memory stay as the game has them.
#pragma once

#include "arcade.h"

#include <algorithm>
#include <cstdint>

namespace neogecomp::ring {

// A word of the program, by its offset in the cartridge
inline uint16_t RomWord(const Board &b, uint32_t at) {
    return at + 1 < b.program.size() ? static_cast<uint16_t>(b.program[at] << 8 | b.program[at + 1]) : 0;
}
inline uint32_t RomLong(const Board &b, uint32_t at) {
    return static_cast<uint32_t>(RomWord(b, at)) << 16 | RomWord(b, at + 2);
}

// Whether the plane whose first sprite is `first` is shown
inline bool Shown(const Board &b, int first) {
    return (b.video.s.vram[0x8200 + first] & 63) != 0;
}

// Where the plane's column 0 is seen, from the board's left edge: as its sprites are placed, near where the camera at `x`
// has it (the work RAM may be a frame ahead)
inline int Moved(const Board &b, int first, int x) {
    const int shown = b.video.s.vram[0x8400 + first] >> 7;
    return -x + (((shown + x + 256) & 511) - 256);
}

// The view kept inside a plane `width` pixels wide whose left edge is seen at `moved`
inline void KeepInside(Board &b, int moved, int width) {
    int &view = b.video.viewLeft;
    view = std::max(moved, std::min(view, moved + width - NeoVideo::kWideWidth));
}

// The plane's columns past the board's edges: `words(column, out)` writes a column's 32 tiles as SCB1 has them (out is
// all `blank` tiles before), or returns false where the map has none
template <typename Words> void Place(Board &b, int first, int moved, uint16_t blank, Words words) {
    auto &video = b.video;
    const int from = (video.viewLeft - moved) >> 4;
    for (int column = from; column < from + 32; column++) {
        NeoVideo::PlacedColumn made{};
        made.sprite = first + (column & 31);
        made.x = moved + column * 16;
        made.given = made.x <= -16 || made.x >= 320;
        if (made.given) {
            for (int row = 0; row < 32; row++) {
                made.words[row * 2] = blank;
            }
            words(column, made.words);
        }
        video.placed.push_back(made);
    }
}

} // namespace neogecomp::ring
