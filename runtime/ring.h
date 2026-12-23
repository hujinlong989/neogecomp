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
// ... and of an address of the 68000's: the second megabyte is seen from 200000
inline uint32_t At(uint32_t address) {
    return address >= 0x200000 ? address - 0x100000 : address;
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
// all `blank` tiles before)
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

// The same for a plane that keeps only the columns in the board's picture on the screen, the rest of its 32 sprites having
// no height: its other columns are added, as high and as far down as those shown, all full size. `words` as above,
// false for no column at all. A plane of other than 32 sprites gives its `count`; `along` is -1 where its sprites go from
// the right to the left
template <typename Words> void Add(Board &b, int first, int moved, uint16_t blank, Words words, int count = 32, int along = 1) {
    auto &video = b.video;
    const uint16_t *vram = video.s.vram;
    int like = -1;
    for (int i = 0; i < count && like < 0; i++) {
        like = (vram[0x8200 + first + i] & 63) && !(vram[0x8200 + first + i] & 64) ? first + i : -1;
    }
    if (like < 0) {
        return;
    }
    // (all that the picture may show wherever the view goes, for NeoVideo::SettledView to see where the scenery ends)
    const int from = (-96 - moved) >> 4;
    for (int column = from; column < from + 32; column++) {
        const int turn = (column * along) % count, sprite = first + (turn < 0 ? turn + count : turn), x = moved + column * 16;
        if ((vram[0x8200 + sprite] & 63) && (vram[0x8400 + sprite] >> 7) == (x & 511)) {
            continue; // (the board shows it)
        }
        NeoVideo::StageColumn made{};
        made.sprite = sprite;
        made.x = x;
        made.y = (0x200 - (vram[0x8200 + like] >> 7)) & 511;
        made.rows = std::min(vram[0x8200 + like] & 63, 32);
        for (int row = 0; row < 32; row++) {
            made.words[row * 2] = blank;
        }
        if (words(column, made.words)) {
            video.columns.push_back(made);
        }
    }
}

// A plane that is not a ring: `count` sprites from `first` have all its columns, and only those in the board's picture have a
// height. The others are added
inline void AddLoaded(Board &b, int first, int count) {
    auto &video = b.video;
    const uint16_t *vram = video.s.vram;
    int shown = 0;
    while (shown < count && !(vram[0x8200 + first + shown] & 63)) {
        shown++;
    }
    if (shown == count || (vram[0x8200 + first + shown] & 64)) {
        return;
    }
    const int at = vram[0x8400 + first + shown] >> 7, moved = (at >= NeoVideo::kWidth ? at - 512 : at) - shown * 16;
    for (int column = 0; column < count; column++) {
        const int x = moved + column * 16;
        if (x <= -112 || x >= 416 || (vram[0x8200 + first + column] & 127)) {
            continue;
        }
        NeoVideo::StageColumn made{};
        made.sprite = first + column;
        made.x = x;
        made.y = (0x200 - (vram[0x8200 + first + shown] >> 7)) & 511;
        made.rows = std::min(vram[0x8200 + first + shown] & 63, 32);
        std::copy_n(&vram[made.sprite * 64], 64, made.words);
        video.columns.push_back(made);
    }
}

// Once every plane is added: the renderer takes the columns in the order of their sprites
inline void Sort(Board &b) {
    std::stable_sort(b.video.columns.begin(), b.video.columns.end(), [](const auto &a, const auto &c) { return a.sprite < c.sprite; });
}

} // namespace neogecomp::ring
