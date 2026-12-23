// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The scenery of Metal Slug 2, X, 3, 4 and 5 in widescreen: the planes' columns past the board's edges.
//
// A plane's block in work RAM, in Metal Slug 2; from +2A on Metal Slug X has each two bytes later (096ED0 and 096F36 write its columns, 0966F4 their sizes, 097058 shows them):
//   +14, +18 (16.16) : where the plane is on the screen, right and up
//   +2A (s16)        : the sprite before its 32, or less than 0 for none
//   +2C (u32)        : +0 (u32) its map (0 or FFFFFFFF: none), a column after another, +8, +A (u16) its width and height
//   +30, +32 (s16)   : the plane's column and row the map's first is at (rows count upward)
//   +34, +36 (s16)   : the first of the 32 columns and rows kept in video memory, both going round 32
//   +3C (u32)        : how tall the columns are, at the entry last used: +0 (u16) from which column, +2 (u8) from which tile,
//                      +3 (u8) tiles shown, then the next, until one from FFFF; from 0 the first. 0: all 32 rows
//   +40 (32 u16)     : for each column kept, what is added to the plane's place in the board's words: Y and tiles shown
//   +81 (u8)         : rows more the tiles are moved by
//   +82, +84 (s16)   : where the plane is shown
//
// From Metal Slug 3 on (kLater) the columns and rows kept are told from +14 and +18, nothing more moves the tiles, and flags say
// which planes repeat: +7A, bit 3 across and bit 4 down.
#pragma once

#include "../../mslug/src/planes.h"

namespace neogecomp::mslug2 {

// (the maps are in the second of the ROM's two banks, whichever is in now: its place in the file is its address)
inline int RomWord(const Board &b, uint32_t at) {
    return at + 1 < b.program.size() ? b.program[at] << 8 | b.program[at + 1] : 0;
}
inline uint32_t RomLong(const Board &b, uint32_t at) {
    return static_cast<uint32_t>(RomWord(b, at)) << 16 | static_cast<uint32_t>(RomWord(b, at + 2));
}

// Where a plane's block has what is needed of it, by the game
struct Layout {
    uint32_t sprite, about, mapColumn, mapRow, keptFrom, keptRow, table, sizes, moreRows, right, up;
    uint32_t flags = 0;                                       // (0: an earlier game)
    uint32_t wide = 8, high = 10;                             // in what +2C points at
    uint32_t (*map)(const Board &b, uint32_t about) = nullptr; // the map's offset in the program; none: as written there
};
constexpr Layout kLayout = {0x2A, 0x2C, 0x30, 0x32, 0x34, 0x36, 0x3C, 0x40, 0x81, 0x82, 0x84};
constexpr Layout kLater = {0x26, 0x2E, 0x32, 0x34, 0, 0, 0x36, 0x3A, 0, 0x7C, 0x7E, 0x7A};

inline bool HasMap(uint32_t map) {
    return map != 0 && map != 0xFFFFFFFF;
}

// Whether the map of the plane at `ground` can fill the wide picture: it is as wide, and is what the board shows (a room
// may be drawn past the end of it)
inline bool FillsPicture(const Board &b, uint32_t ground, const Layout &at = kLayout) {
    const uint32_t about = runngun::Long(b, ground + at.about);
    if (!about || !HasMap(RomLong(b, about)) || (at.flags && (runngun::Byte(b, ground + at.flags) & 8))) {
        return true;
    }
    const int wide = RomWord(b, about + at.wide);
    const int middle = ((160 - runngun::SWord(b, ground + at.right)) >> 4) - runngun::SWord(b, ground + at.mapColumn);
    return wide * 16 >= NeoVideo::kWideWidth && middle < wide;
}

inline void AddPlane(Board &b, uint32_t plane, const Layout &in) {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SWord;
    using runngun::Word;
    auto &video = b.video;
    const uint16_t *vram = video.s.vram;
    const uint32_t about = Long(b, plane + in.about);
    const int first = SWord(b, plane + in.sprite) + 1;
    if (first <= 0 || first + 32 > 381 || (about && !HasMap(RomLong(b, about)))) {
        return;
    }
    const uint32_t map = !about ? 0 : in.map ? in.map(b, about) : RomLong(b, about), table = Long(b, plane + in.table);
    const int wide = about ? RomWord(b, about + in.wide) : 0, high = about ? RomWord(b, about + in.high) : 0;
    // A far one may be as wide as what is kept, and repeats: video memory has all of it (one without a map here was put there
    // another way). One about as wide as the board's picture ends at its edges: its mirror image goes on from there
    const int flags = in.flags ? Byte(b, plane + in.flags) : 0;
    const bool repeats = !about || wide == 32 || (flags & 8), down = flags & 16, mirrored = about && !repeats && wide >= 20 && wide < 26;
    const int mapColumn = SWord(b, plane + in.mapColumn), mapRow = SWord(b, plane + in.mapRow), moreRows = in.moreRows ? Byte(b, plane + in.moreRows) : 0;
    const int keptFrom = in.flags ? (-96 - SWord(b, plane + 0x14)) >> 4 : SWord(b, plane + in.keptFrom);
    const int keptRow = in.flags ? ((0x27F - SWord(b, plane + 0x18)) >> 4) - 31 : SWord(b, plane + in.keptRow);
    const auto size = [&](int slot) { return Word(b, plane + in.sizes + static_cast<uint32_t>(slot) * 2); };
    // Where the board has it now (work RAM may already be the next frame's)
    int right = SWord(b, plane + in.right), up = SWord(b, plane + in.up);
    bool shown = false;
    for (int i = 0; i < 32 && !shown; i++) {
        const uint16_t place = vram[0x8200 + first + i];
        if (place & 63) {
            shown = true;
            right = nazca::Nearest(right, (vram[0x8400 + first + i] >> 7) - i * 16);
            up = nazca::Nearest(up, (place >> 7) - (size(i) >> 7));
        }
    }
    if (!shown) {
        return;
    }
    const int from = (video.viewLeft - right) >> 4, to = (video.viewLeft + NeoVideo::kWideWidth - 1 - right) >> 4;
    for (int column = from; column <= to; column++) {
        const int slot = column & 31, x = column * 16 + right;
        int c = column - mapColumn;
        const bool past = c < 0 || c >= wide;
        if (past && mirrored) {
            c = c < 0 ? -1 - c : 2 * wide - 1 - c;
        } else if (past && repeats && about) {
            c = (c % wide + wide) % wide;
        }
        if (about && (c < 0 || c >= wide)) {
            continue;
        }
        if (!(past && mirrored) && (vram[0x8200 + first + slot] & 63) && (vram[0x8400 + first + slot] >> 7) == (x & 511) && x > -16 && x < 336) {
            continue; // (the board shows it)
        }
        NeoVideo::StageColumn made{};
        made.sprite = first + slot;
        made.x = x;
        uint16_t shape = size(slot);
        if (!about || (!past && column >= keptFrom && column < keptFrom + 32)) {
            std::copy_n(&vram[made.sprite * 64], 64, made.words);
        } else {
            if (!table) {
                shape = 0x21;
            } else if (table != 0xFFFFFFFF) {
                // (a table has a few dozen entries: no further, should the block hold anything else)
                uint32_t at = table;
                for (int i = 0; i < 256 && RomWord(b, at) != 0 && c < RomWord(b, at); i++) {
                    at -= 4;
                }
                for (int i = 0; i < 256 && c >= RomWord(b, at + 4); i++) {
                    at += 4;
                }
                const int about2 = RomWord(b, at + 2), tall = about2 & 0xFF;
                shape = tall >= 0x20 && !in.flags ? 0x21 : static_cast<uint16_t>(((((mapRow + 1 - (about2 >> 8)) << 3) & 0xFF) << 8) | tall);
            }
            const int shift = (shape >> 11) + moreRows;
            for (int row = keptRow; row < keptRow + 32; row++) {
                int r = mapRow - row;
                if (down && high) {
                    r = (r % high + high) % high;
                }
                if (r < 0 || r >= high) {
                    continue;
                }
                const uint32_t tile = map + static_cast<uint32_t>(c * high + r) * 4;
                const int place = (~row + shift) & 31;
                made.words[place * 2] = static_cast<uint16_t>(RomWord(b, tile));
                made.words[place * 2 + 1] = static_cast<uint16_t>(RomWord(b, tile + 2) ^ (past && mirrored ? 1 : 0));
            }
        }
        made.rows = shape & 63;
        made.y = (0x200 - ((up + (shape >> 7)) & 511)) & 511;
        if (made.rows) {
            video.columns.push_back(made);
        }
    }
}

// Every plane's columns past the board's edges
template <size_t N> void PlaceColumns(Board &b, const uint32_t (&planes)[N], const Layout &in = kLayout) {
    auto &video = b.video;
    video.columns.clear();
    video.viewLeft = video.SettledView();
    for (const uint32_t plane : planes) {
        AddPlane(b, plane, in);
    }
    std::stable_sort(video.columns.begin(), video.columns.end(), [](const auto &a, const auto &c) { return a.sprite < c.sprite; });
}

} // namespace neogecomp::mslug2
