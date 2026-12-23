// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "fight.h"
#include "native68k.h"

#include <algorithm>

namespace neogecomp::fight {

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
// the wider arena, on the wider screen and whole
inline bool FurySeen(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    const int left = static_cast<int16_t>(c.d[7]), right = static_cast<int16_t>(c.d[6]);
    if (WideArena(b) && right > b.video.viewLeft - 16 && left < b.video.viewLeft + NeoVideo::kWideWidth + 16) {
        c.d[6] &= 0xFFFF0000;
        c.d[7] &= 0xFFFF0000;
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
        if ((dx >= 0 && dx <= 20) || column < 0 || column >= columns) {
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
// sprites come free.
template<uint32_t Planes, uint32_t Camera, uint32_t Columns = 0x70, uint32_t Map = 0x82> void FuryStage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    video.viewLeft = FuryRoom<Camera>(b, true) - FuryRoom<Camera>(b, false) - NeoVideo::kMargin;
    for (uint32_t plane = Planes; plane < Planes + 0x400; plane += 0x100) {
        const int mask = Word(b, plane + 0x30) & 0xFFFF, columns = Word(b, plane + Columns), rows = Word(b, plane + Columns + 2);
        const uint32_t map = static_cast<uint32_t>(Word(b, plane + Map) & 0xFFFF) << 16 | (Word(b, plane + Map + 2) & 0xFFFF);
        const int ring = (mask + 1) / 16;
        if (rows < 1 || rows > 16 || columns < 21 || columns > ring || ring > 256 || map < 0x100000 ||
            map + columns * 64 > 0x110000) {
            continue;
        }
        const int scroll = Word(b, plane + 0x20) & mask, x = -(scroll & 15), left = scroll / 16;
        auto word = [&](int column, int i) { return static_cast<uint16_t>(Word(b, map + column * 64 + i * 2)); };
        for (int n = 1; n + 20 < 381; ++n) {
            const int at = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
            if (at == x && (v[0x8200 + n] & 127) == rows && (v[0x8214 + n] & 64) && v[0x8000 + n] == 0xFFF && left < columns &&
                FurySame(v, n, left, rows, word)) {
                FuryColumns(video, n, x, left, columns, rows, columns == ring ? ring : 0, word);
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
        video.layers.push_back({first, columns, x - (lead - first) * 16, (512 - (v[0x8200 + lead] >> 7)) & 511, rows, 256, 255});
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
        const int slot = (height >= 0x8400 ? Word(b, plane + 0x64) & 0xFFFF : height) - 0x8200, ring = ((Word(b, plane + 0x5A) & 0xFFFF) + 1) / 16;
        uint32_t map = static_cast<uint32_t>(Word(b, plane + 0x4C) & 0xFFFF) << 16 | (Word(b, plane + 0x4E) & 0xFFFF);
        const bool ram = map >= 0x100000 && map < 0x110000;
        if (map >= 0x200000) {
            map += Bank * 0x100000 - 0x100000;
        }
        if (rows < 1 || rows > 32 || (columns < 21 && columns != ring) || columns < 1 || columns > 256 || left < 0 || left >= columns || slot < 1 || slot > 380 ||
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
        // (the sprites are made twice over, 190 apart, and shown in turn: the one shown now, its scroll a frame behind)
        for (const int n : {slot, slot - 190, slot + 190}) {
            if (n < 1 || n + 20 >= 381 || (v[0x8200 + n] & 127) != rows || !(v[0x8214 + n] & 64) || v[0x8000 + n] != 0xFFF) {
                continue;
            }
            const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
            for (const int column : {left, left - 1, left + 1}) {
                if (x <= 0 && x > -16 && column >= 0 && column < columns && FurySame(v, n, column, rows, word)) {
                    FuryColumns(video, n, x, column, columns, rows, columns == ring ? ring : 0, word, height >= 0x8400 && plane == Planes + 0x300);
                    break;
                }
            }
            break;
        }
    }
}

} // namespace neogecomp::fight
