// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once
#include "one_game.h"

// Widescreen in ADK's World Heroes games. Their stages are blocks of 256 by 256 pixels with a table of neighbours for each
// side, their cells packed in runs, four quarters of 8 by 8 cells to a block.

#include "fight.h"
#include "native68k.h"

#include <algorithm>
#include <array>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

using AdkQuarter = std::array<std::array<uint16_t, 2>, 64>;

inline uint8_t AdkByte(const Board &b, uint32_t at) {
    at -= at >= 0x200000 ? 0x100000 : 0; // (the second megabyte)
    return at < b.program.size() ? b.program[at] : 0;
}
inline int AdkWord(const Board &b, uint32_t at) { return AdkByte(b, at) << 8 | AdkByte(b, at + 1); }
inline uint32_t AdkLong(const Board &b, uint32_t at) { return static_cast<uint32_t>(AdkWord(b, at)) << 16 | AdkWord(b, at + 2); }

// A run: a byte with its kind and how many cells follow the first, the first cell (its second word, then its tile), and for
// each other cell only the bytes that change
inline void AdkUnpack(const Board &b, uint32_t at, AdkQuarter &out) {
    for (size_t cell = 0; cell < out.size();) {
        const int run = AdkByte(b, at), more = run & 63, kind = run >> 6;
        int look = AdkWord(b, at + 1), tile = AdkWord(b, at + 3);
        at += 5;
        const bool same = kind == 0 && more && (look & 12) == 12;
        if (same) {
            look &= 0xFFF3;
        }
        for (int i = 0; i <= more && cell < out.size(); ++i) {
            if (i && !same) {
                if (kind == 0) {
                    look = (look & 0xFF00) | AdkByte(b, at++);
                } else if (kind == 1) {
                    look = (look & 0xFF) | AdkByte(b, at++) << 8;
                } else if (kind == 3) {
                    look = AdkWord(b, at);
                    at += 2;
                }
                tile = (tile & 0xFF00) | AdkByte(b, at++);
            }
            out[cell++] = {static_cast<uint16_t>(tile), static_cast<uint16_t>(look)};
        }
    }
}

template<uint32_t Camera, int Low, int High> int AdkRoom(const Board &b, bool right) {
    const int camera = Word(b, Camera);
    return std::clamp(right ? High - camera : camera - Low, 0, NeoVideo::kMargin);
}

// The columns past both sides of a plane: 21 columns going round, each 32 rows going round too (or fewer, that stay).
// Its object: +216 where the picture's left is in its block, +20A its bottom, +222 and +22E the same in the ring, +238 the
// blocks, +244 the block, +246 the first sprite, +250 +268 +274 the blocks above, to the right and to the left
inline void AdkColumns(Board &b, uint32_t object) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    const auto pointer = [&](uint32_t at) { return static_cast<uint32_t>(Word(b, object + at) & 0xFFFF) << 16 | (Word(b, object + at + 2) & 0xFFFF); };
    const uint32_t blocks = pointer(0x238), above = pointer(0x250), right = pointer(0x268), left = pointer(0x274);
    const int first = Word(b, object + 0x246), ring = Word(b, object + 0x22E);
    if (!blocks || !above || !right || !left || first < 1 || first + 21 > 381 || ring < 0 || ring >= 336) {
        return;
    }
    // The sprite at the picture's left as shown, a frame behind the object
    int lead = 0;
    while (lead < 21 && ((v[0x8200 + first + lead] & 64) || ((v[0x8400 + first + lead] >> 7) + 15) % 512 > 15)) {
        ++lead;
    }
    if (lead == 21 || v[0x8000 + first] != 0xFFF) {
        return;
    }
    const int x = ((v[0x8400 + first + lead] >> 7) + 15) % 512 - 15;
    const int behind = (lead - ring / 16 + 31) % 21 - 10;
    // (a plane of fewer rows moves with all of them, over or under the picture's edge: a ship at sea's)
    const int rows = v[0x8200 + first] & 63, bottom = rows < 32 ? 0 : Word(b, object + 0x20A) & 0xF0, turn = (Word(b, object + 0x222) & 511) / 16;
    for (int dx = -6; dx <= 26; ++dx) {
        if (dx >= 0 && dx <= 20) {
            continue;
        }
        int column = (Word(b, object + 0x216) & 255) / 16 + behind + dx, block = Word(b, object + 0x244);
        for (; column < 0 && block; column += 16) {
            block = AdkWord(b, left + static_cast<uint32_t>(block) * 2);
        }
        for (; column >= 16 && block; column -= 16) {
            block = AdkWord(b, right + static_cast<uint32_t>(block) * 2);
        }
        if (!block) {
            continue;
        }
        auto &extra = video.extra.emplace_back();
        extra.anchor = first;
        extra.x = x + dx * 16;
        std::fill(std::begin(extra.words), std::end(extra.words), uint16_t{0});
        AdkQuarter quarter;
        uint32_t have = 0;
        for (int up = 0; up < 17; ++up) {
            const int y = bottom + up * 16;
            const int part = y < 256 ? block : AdkWord(b, above + static_cast<uint32_t>(block) * 2);
            const int row = rows >= 32 ? 31 - ((turn + up) & 31) : 15 - y / 16;
            if (!part || row < 0 || row >= std::min(rows, 32)) {
                continue;
            }
            const uint32_t from = AdkLong(b, blocks + static_cast<uint32_t>(part) * 16 + (column >= 8 ? 8 : 0) + (y & 128 ? 0 : 4));
            if (from != have) {
                AdkUnpack(b, from, quarter);
                have = from;
            }
            const auto &cell = quarter[static_cast<size_t>((~y >> 4 & 7) * 8 + (column & 7))];
            extra.words[row * 2] = cell[0];
            extra.words[row * 2 + 1] = cell[1];
        }
    }
}

// The camera's plane is the object at Camera - 216, 4 before the far one. Where it has no blocks its 32 columns are the floor
// and what stands on it, all 512 pixels around, each line with its own X.
template<uint32_t Camera, int Low, int High> void AdkStage(Board &b) {
    constexpr uint32_t near = Camera - 0x216;
    b.video.viewLeft = AdkRoom<Camera, Low, High>(b, true) - AdkRoom<Camera, Low, High>(b, false) - NeoVideo::kMargin;
    AdkColumns(b, near + 4);
    if (Word(b, near + 0x250) || Word(b, near + 0x252)) {
        AdkColumns(b, near);
    } else {
        b.video.ringFirst = Word(b, near + 0x246);
        b.video.ringCount = 33;
    }
}

// As the game asks whether a fighter is past the walls, Walls being where it keeps the left one and then the right one, 128
// to a pixel, on the screen: they are moved out in the wider arena and put back after it
template<uint32_t Walls, int Left, int Right, uint32_t Camera, int Low, int High> bool AdkWalls(M68K &c) {
    auto &b = static_cast<Board &>(c.bus);
    const int left = Word(b, Walls) & 0xFFFF, right = Word(b, Walls + 2) & 0xFFFF, most = NeoVideo::kMargin * 128;
    if (left > Left || left < Left - most || right < Right || right > Right + most) {
        return false; // (a scene of its own)
    }
    const bool wide = WideArena(b);
    const int toLeft = wide ? Left - AdkRoom<Camera, Low, High>(b, false) * 128 : Left;
    const int toRight = wide ? Right + AdkRoom<Camera, Low, High>(b, true) * 128 : Right;
    if (left != toLeft) {
        SetWord(b, Walls, toLeft);
    }
    if (right != toRight) {
        SetWord(b, Walls + 2, toRight);
    }
    return false;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
