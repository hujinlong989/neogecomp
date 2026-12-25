// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "native68k.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// How much further than the board's picture the wider one shows on a side: none past the end of the stage. End: how far
// the camera goes, or where the game keeps that, or (kColumns and the address) how many columns the stage has
constexpr uint32_t kColumns = 0x80000000;
template<uint32_t Camera, uint32_t End = 320> int FuryRoom(const Board &b, bool right) {
    const int camera = Word(b, Camera), end = End < 0x100000 ? static_cast<int>(End)
                                            : End >= kColumns ? std::max(Word(b, End & ~kColumns) * 16 - 320, 0) : Word(b, End);
    return std::clamp(right ? end - camera : camera, 0, NeoVideo::kMargin);
}

// The register (D0 from Special on, D1 before) is the nearest a fighter may come to an edge of the picture, 16.16
// (or One to a pixel). The camera is added to it afterwards.
template<uint32_t Camera, bool right, uint32_t End = 320, int Register = 0, int One = 65536> bool FuryWall(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        c.d[Register] += FuryRoom<Camera, End>(b, right) * (right ? One : -One);
    }
    return false;
}

// Where the game asks whether an object (D7 its left, D6 its right) is on the screen, and which of its columns are: in
// the wider arena, on the wider screen and whole. Columns (Fatal Fury 3 on, where it is kept to columns): the hook's own
// address; one so long that it goes round the hardware's 512 pixels (words sliding in) would be seen at the other
// side too: only its columns on the wider screen are shown (+16 of the object A4, the first the top bit; +12 how many, less one)
template<uint32_t Columns = 0> bool FurySeen(M68K &c) {
    auto &b = static_cast<Board &>(c.bus);
    const int left = static_cast<int16_t>(c.d[7]), right = static_cast<int16_t>(c.d[6]), from = b.video.viewLeft, to = from + NeoVideo::kWideWidth;
    if (!WideShown(b) || right <= from - 16 || left >= to + 16) {
        return false;
    }
    if (Columns && right > left && (right > from + 512 || left < to - 512)) {
        const uint32_t object = c.a[4];
        const int columns = Byte(b, object + 0x12) + 1;
        uint32_t shown = 0;
        for (int i = 0; i < columns && i < 32; ++i) {
            const int x = left + (right - left) * i / columns, end = left + (right - left) * (i + 1) / columns;
            shown |= end > from && x < to ? 0x80000000u >> i : 0;
        }
        SetWord(b, object + 0x16, static_cast<uint16_t>(shown >> 16));
        SetWord(b, object + 0x18, static_cast<uint16_t>(shown));
        c.pc = Columns + 0x28;
        return true;
    }
    c.d[6] &= 0xFFFF0000;
    c.d[7] &= 0xFFFF0000;
    return false;
}

// From Fatal Fury 3 on a thing in the stage is asked for its place first (D2 its left, D3 its right) and not put on the list
// of what is drawn when that is past the picture
inline bool FuryListed(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    const int left = static_cast<int16_t>(c.d[2]), right = static_cast<int16_t>(c.d[3]), from = b.video.viewLeft;
    if (WideShown(b) && right > from - 16 && left < from + NeoVideo::kWideWidth + 16) {
        c.d[2] &= 0xFFFF0000;
        c.d[3] &= 0xFFFF0000;
    }
    return false;
}

// A plane's columns past both sides of the picture, drawn with its chain of 21 columns from sprite n: `word` gives the
// map's words by column, `left` the column at x. ring: how many columns before it goes round (0: it does not). mirrored: past
// its ends it goes on as in a mirror
template<class Words>
void FuryColumns(NeoVideo &video, int n, int x, int left, int columns, int rows, int ring, Words word, bool mirrored = false) {
    for (int dx = -6; dx <= 26; ++dx) {
        int column = ring ? (left + dx + ring) % ring : left + dx;
        const bool turned = mirrored && (column < 0 || column >= columns);
        if (turned) {
            column = column < 0 ? -1 - column : 2 * columns - 1 - column;
        }
        if ((dx >= 0 && dx <= 20 && !(turned && dx == 20)) || column < 0 || column >= columns) {
            continue;
        }
        auto &extra = video.extra.emplace_back();
        extra.anchor = n;
        extra.x = x + dx * 16;
        for (int i = 0; i < 64; ++i) {
            extra.words[i] = i < rows * 2 ? static_cast<uint16_t>(word(column, i) ^ (turned && (i & 1) ? 1 : 0)) : 0;
        }
    }
}

template<class Words> bool FurySame(const uint16_t *v, int n, int column, int rows, Words word) {
    for (int i = 0; i < rows * 2; ++i) {
        if (v[n * 64 + i] != word(column, i)) {
            return false;
        }
    }
    return true;
}

// Fatal Fury 2 and Special. The four planes, an object each: +20 its scroll, +30 the mask it goes round by, +70 (in 2, +64)
// its columns, then its rows, +82 (in 2, +74) its map in work RAM, 16 tiles to a column. Each is shown as one chain of 21 columns, whichever
// sprites come free. One that ends (a sky of a single screen: Big Bear's) goes on as in a mirror.
template<uint32_t Planes, uint32_t Camera, uint32_t Columns = 0x70, uint32_t Map = 0x82> void FuryStage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    video.viewLeft = FuryRoom<Camera>(b, true) - FuryRoom<Camera>(b, false) - NeoVideo::kMargin;
    for (uint32_t plane = Planes; plane < Planes + 0x400; plane += 0x100) {
        const int mask = Word(b, plane + 0x30) & 0xFFFF, columns = Word(b, plane + Columns), rows = Word(b, plane + Columns + 2);
        const uint32_t map = static_cast<uint32_t>(Word(b, plane + Map) & 0xFFFF) << 16 | (Word(b, plane + Map + 2) & 0xFFFF);
        const int ring = (mask + 1) / 16;
        if (rows < 1 || rows > 16 || columns < 20 || columns > ring || ring > 256 || map < 0x100000 ||
            map + columns * 64 > 0x110000) {
            continue;
        }
        const int scroll = Word(b, plane + 0x20) & mask, x = -(scroll & 15), left = scroll / 16;
        auto word = [&](int column, int i) { return static_cast<uint16_t>(Word(b, map + column * 64 + i * 2)); };
        for (int n = 1; n + 20 < 381; ++n) {
            const int at = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
            if (at == x && (v[0x8200 + n] & 127) == rows && (v[0x8214 + n] & 64) && v[0x8000 + n] == 0xFFF && left < columns &&
                FurySame(v, n, left, rows, word)) {
                FuryColumns(video, n, x, left, columns, rows, columns == ring ? ring : 0, word, columns != ring);
                break;
            }
        }
    }
}

// The first game. All of a plane's columns are always in video memory, those off the screen with no height. A plane's object,
// 80 long: +3C its rows, +3E its columns, +4E where its first sprite's zoom is written (SCB2).
template<uint32_t Planes, uint32_t Camera, uint32_t End> void FuryFirstStage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    video.viewLeft = FuryRoom<Camera, End>(b, true) - FuryRoom<Camera, End>(b, false) - NeoVideo::kMargin;
    for (uint32_t plane = Planes; plane < Planes + 0x180; plane += 0x80) {
        const int rows = Word(b, plane + 0x3C), columns = Word(b, plane + 0x3E), first = (Word(b, plane + 0x4E) & 0xFFFF) - 0x8000;
        if (rows < 1 || rows > 32 || columns < 1 || first < 1 || first + columns > 381) {
            continue;
        }
        int lead = first;
        while (lead < first + columns && ((v[0x8200 + lead] & 127) != rows || v[0x8000 + lead] != 0xFFF)) {
            ++lead;
        }
        if (lead == first + columns) {
            continue;
        }
        const int x = ((v[0x8400 + lead] >> 7) + 128) % 512 - 128;
        const int left = x - (lead - first) * 16;
        video.layers.push_back({first, columns, left, (512 - (v[0x8200 + lead] >> 7)) & 511, rows, 256, 255, false, true});
        // (past its ends, as in a mirror: the sky behind Geese's tower ends a little too soon)
        for (int i = -4; i < columns + 4; ++i) {
            const int at = left + i * 16, of = i < 0 ? -1 - i : 2 * columns - 1 - i;
            if ((i >= 0 && i < columns) || of < 0 || of >= columns || at <= -NeoVideo::kMargin * 2 - 16 || at >= 320 + NeoVideo::kMargin * 2) {
                continue;
            }
            auto &extra = video.extra.emplace_back();
            extra.anchor = lead;
            extra.x = at;
            for (int w = 0; w < 64; ++w) {
                extra.words[w] = static_cast<uint16_t>(v[(first + of) * 64 + w] ^ (w & 1));
            }
        }
    }
}

// From Fatal Fury 3 on. A plane's object: +48 and +4A its columns and rows, +4C its map (in the program, in
// Bank of its second ROM from 200000 on, or in work RAM), +50 the column at
// the picture's left, +5A the mask it goes round by, +60 where its chain's height is written (SCB3). Hon Fu's stage in Fatal
// Fury 3 has five planes, not four, and that 4 further on, their X before it; its sea, the fourth, ends too soon.
template<uint32_t Planes, uint32_t Camera, uint32_t End = 320, uint32_t Bank = 0> void FuryRomStage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    const auto &rom = b.program;
    video.viewLeft = FuryRoom<Camera, End>(b, true) - FuryRoom<Camera, End>(b, false) - NeoVideo::kMargin;
    for (uint32_t plane = Planes; plane < Planes + 0x500; plane += 0x100) {
        const int columns = Word(b, plane + 0x48), rows = Word(b, plane + 0x4A), left = Word(b, plane + 0x50);
        const int height = Word(b, plane + 0x60) & 0xFFFF;
        const int ring = ((Word(b, plane + 0x5A) & 0xFFFF) + 1) / 16;
        uint32_t map = static_cast<uint32_t>(Word(b, plane + 0x4C) & 0xFFFF) << 16 | (Word(b, plane + 0x4E) & 0xFFFF);
        const bool ram = map >= 0x100000 && map < 0x110000;
        if (map >= 0x200000) {
            map += Bank * 0x100000 - 0x100000;
        }
        if (rows < 1 || rows > 32 || (columns < 21 && columns != ring) || columns < 1 || columns > 512 || left < 0 || left >= columns ||
            map + columns * rows * 4 > (ram ? 0x110000 : rom.size())) {
            continue;
        }
        auto word = [&](int column, int i) {
            const uint32_t at = map + (column * rows * 2 + i) * 2;
            if (ram) {
                return static_cast<uint16_t>(Word(b, at));
            }
            return static_cast<uint16_t>(rom[at] << 8 | rom[at + 1]);
        };
        // (its sprites: the chain and the column most of whose tiles its map has. The board makes them twice over and shows
        // the two in turn, a frame behind the object; as a plane comes in or leaves, the others move to other sprites too)
        int first = 0, best = 0, most = rows;
        for (int n = 1; n + 20 < 381; ++n) {
            if ((v[0x8200 + n] & 127) != rows || !(v[0x8214 + n] & 64) || v[0x8000 + n] != 0xFFF) {
                continue;
            }
            for (const int column : {left, left - 1, left + 1, left - 2, left + 2}) {
                int same = 0;
                for (int i = 0; column >= 0 && column < columns && i < rows * 2; ++i) {
                    same += v[n * 64 + i] == word(column, i);
                }
                if (same > most) {
                    most = same;
                    best = column;
                    first = n;
                }
            }
        }
        const int x = ((v[0x8400 + first] >> 7) + 128) % 512 - 128;
        if (first && x <= 16 && x > -32) {
            FuryColumns(video, first, x, best, columns, rows, columns == ring ? ring : 0, word, height >= 0x8400 && plane == Planes + 0x300);
        }
    }
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
