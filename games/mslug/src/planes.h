// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The scenery of Nazca's engine in widescreen: its planes' columns past the board's edges, for the Metal Slug games.
//
// A plane's block in work RAM (games/mslug: 051C82 writes its columns, 051F94 shows them):
//   +4, +8 (16.16)   : how far it has moved, right and down
//   +0E (u32)        : its map: +0, +2 (u16) its width and height in tiles, +4 (u32) the tiles, a column after another
//   +12 (u32)        : how tall its columns are, by their place: +0 (u16) from which, +2 (u8) tiles shown, +3 (u8) from which
//                      one, then the next, until one from FFFF. None: +27 and +26 for all
//   +16 (s16)        : where the columns kept in video memory begin, from the board's left edge; +1A (u16) how many they are
//   +22, +24 (u16)   : the column and the row of video memory the map's first is in, both going round 32
//   +28 (u16)        : its sprites, 32 from the one after this
//   +32, +52 (32 u8) : for each of them the tiles shown, and the row of video memory they begin at
#pragma once

#include "../../../runtime/runngun.h"

#include <algorithm>
#include <cstdlib>

namespace neogecomp::nazca {

inline int RomWord(const Board &b, uint32_t at) {
    if (at >= 0x200000) {
        at = b.l.bankBase + (at & 0xFFFFF);
    }
    return at + 1 < b.program.size() ? b.program[at] << 8 | b.program[at + 1] : 0;
}
inline uint32_t RomLong(const Board &b, uint32_t at) {
    return static_cast<uint32_t>(RomWord(b, at)) << 16 | static_cast<uint32_t>(RomWord(b, at + 2));
}
// The nearest number to `value` that is `shown` in nine bits
inline int Nearest(int value, int shown) {
    return value + (((shown - value + 256) & 511) - 256);
}

inline void AddPlane(Board &b, uint32_t plane) {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SWord;
    using runngun::Word;
    auto &video = b.video;
    const uint16_t *vram = video.s.vram;
    const uint32_t map = Long(b, plane + 0x0E);
    if (!map) {
        return;
    }
    const int wide = RomWord(b, map), high = RomWord(b, map + 2), ringX = Word(b, plane + 0x22), ringY = Word(b, plane + 0x24);
    const int first = Word(b, plane + 0x28) + 1;
    const uint32_t tiles = RomLong(b, map + 4);
    // Where the board has it now (work RAM may already be the next frame's)
    int moved = SWord(b, plane + 4), down = SWord(b, plane + 8);
    bool shown = false;
    for (int i = 0; i < 32 && !shown; i++) {
        const uint16_t place = vram[0x8200 + first + i];
        if (place & 63) {
            shown = true;
            moved = -Nearest(-moved, (vram[0x8400 + first + i] >> 7) - (i - ringX) * 16);
            down = Nearest(down, (place >> 7) - (ringY + Byte(b, plane + 0x52 + static_cast<uint32_t>(i))) * 16);
        }
    }
    if (!shown) {
        return;
    }
    const int keptFrom = (moved + SWord(b, plane + 0x16)) >> 4, keptTo = keptFrom + Word(b, plane + 0x1A);
    const int from = (moved + video.viewLeft) >> 4, to = (moved + video.viewLeft + NeoVideo::kWideWidth - 1) >> 4;
    for (int column = from; column <= to; column++) {
        const int slot = (column + ringX) & 31;
        if (vram[0x8200 + first + slot] & 63) {
            const int at = vram[0x8400 + first + slot] >> 7;
            if (((column * 16 - moved) & 511) == at && column * 16 - moved > -16 && column * 16 - moved < 336) {
                continue; // (the board shows it)
            }
        }
        NeoVideo::StageColumn made{};
        made.sprite = first + slot;
        made.x = column * 16 - moved;
        int rows = Byte(b, plane + 0x32 + static_cast<uint32_t>(slot)), begin = Byte(b, plane + 0x52 + static_cast<uint32_t>(slot));
        // (past the map's ends the plane goes on round what is in video memory, as the board shows it: before its beginning
        // what was passed last, but nothing after an end the board has not come to)
        if (column >= wide && ((moved + 311) >> 4) < wide) {
            continue;
        }
        if ((column >= keptFrom && column < keptTo) || column < 0 || column >= wide) {
            std::copy_n(&vram[made.sprite * 64], 64, made.words);
        } else {
            rows = Byte(b, plane + 0x27);
            begin = Byte(b, plane + 0x26);
            uint32_t at = Long(b, plane + 0x12);
            if (at) {
                // (a table has a few dozen entries: no further, should the block hold anything else)
                for (int i = 0; i < 256 && column < RomWord(b, at) && RomWord(b, at) != 0; i++) {
                    at -= 4;
                }
                for (int i = 0; i < 256 && column >= RomWord(b, at + 4) && RomWord(b, at + 4) != 0xFFFF; i++) {
                    at += 4;
                }
                rows = RomWord(b, at + 2) >> 8;
                begin = -((RomWord(b, at + 2) & 0xFF) + ringY) & 31;
            }
            const int top = (down + SWord(b, plane + 0x18)) >> 4;
            for (int row = std::max(top, 0); row < top + 32 && row < high; row++) {
                const uint32_t tile = tiles + static_cast<uint32_t>(column * high + row) * 4;
                const int place = (row + ringY + begin) & 31;
                made.words[place * 2] = static_cast<uint16_t>(RomWord(b, tile));
                made.words[place * 2 + 1] = static_cast<uint16_t>(RomWord(b, tile + 2));
            }
        }
        made.rows = rows & 63;
        made.y = (0x200 - ((down + (ringY + begin) * 16) & 511)) & 511;
        if (made.rows) {
            video.columns.push_back(made);
        }
    }
}

// Whether the map of the plane at `ground` is as wide as the wide picture (a boss's room and a climb may not be)
inline bool FillsPicture(const Board &b, uint32_t ground) {
    const uint32_t map = runngun::Long(b, ground + 0x0E);
    return !map || RomWord(b, map) * 16 >= NeoVideo::kWideWidth;
}

// Every plane's columns past the board's edges
template <size_t N> void PlaceColumns(Board &b, const uint32_t (&planes)[N]) {
    auto &video = b.video;
    video.columns.clear();
    video.viewLeft = video.SettledView();
    for (const uint32_t plane : planes) {
        AddPlane(b, plane);
    }
    std::stable_sort(video.columns.begin(), video.columns.end(), [](const auto &a, const auto &c) { return a.sprite < c.sprite; });
}

} // namespace neogecomp::nazca
