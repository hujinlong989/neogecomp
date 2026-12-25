// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "native68k.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// At the fighter clamp D0 is X relative to the camera, D1 the camera. Translate
// the nearer boundary into the original 32..288 test and undo that translation
// in the world position used when the game pushes a fighter back inside it.
inline bool KofWalls(M68K &c) {
    if (WideArena(static_cast<Board &>(c.bus))) {
        constexpr int margin = NeoVideo::kMargin << 16;
        const int shift = static_cast<int32_t>(c.d[0]) < (160 << 16) ? margin : -margin;
        c.d[0] += shift;
        c.d[1] -= shift;
    }
    return false;
}

// D7 is the final 16.16 camera position. Keep the outermost fighter at the
// same world coordinate when the screen grows.
inline bool KofCamera(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        const int lo = Word(b, c.a[4] + 0xA4) + NeoVideo::kMargin;
        const int hi = Word(b, c.a[4] + 0xA8) - NeoVideo::kMargin;
        if (lo <= hi) {
            c.d[7] = std::clamp(static_cast<int32_t>(c.d[7]), lo * 65536, hi * 65536);
        }
    }
    return false;
}

// A plane's map: its columns one after another, a tile's two words a row (the plane's +64 the rows, +68 the map's place).
// The word there, or -1
inline int KofMapWord(const Board &b, uint32_t at) {
    const size_t place = at < 0x100000 ? at : at >= 0x200000 && at < 0x300000 ? b.l.bankBase + (at & 0xFFFFF) : b.program.size();
    return place + 1 < b.program.size() ? b.program[place] << 8 | b.program[place + 1] : -1;
}

// Each plane has its own scroll and a ring of SCB1 columns. The game disables
// the columns beyond its window in SCB3 but keeps their tile data in the ring.
// KOF '95 has no width in columns: Width reads it from the plane's map.
template<uint32_t Left, int (*Width)(const Board &, uint32_t) = nullptr> void KofStage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    constexpr int side = NeoVideo::kMargin;
    std::fill_n(video.sceneOffset, 381, 0);
    video.shiftedScene = false;
    const int camera = Word(b, Left);
    const int lo = Word(b, Left + 0x8C), hi = Word(b, Left + 0x90);
    if (hi - lo >= 2 * side) {
        video.viewLeft = std::clamp(std::clamp(camera, lo + side, hi - side) - camera - side, -2 * side, 0);
    }
    // The portrait pair follows the actors, so its indices change every frame.
    // Both portraits are three columns wide, at X 8 and 264 (12 and 260 in 96).
    for (int n = 1; n + 5 < 381 && video.viewLeft != -side; ++n) {
        const int x = v[0x8400 + n] >> 7;
        const int y = (512 - (v[0x8200 + n] >> 7)) & 511;
        if ((x == 8 || x == 264 || x == 12 || x == 260) && (y == 16 || y == 24) && (v[0x8400 + n + 3] >> 7) == 272 - x &&
            v[0x8200 + n] == v[0x8200 + n + 3] && (v[0x8201 + n] & v[0x8202 + n] & 64)) {
            video.sceneOffset[n] = video.sceneOffset[n + 3] = video.viewLeft + side;
            break;
        }
    }
    for (uint32_t plane = Left; plane < Left + 0x1000; plane += 0x100) {
        const int first = (Word(b, plane + 0x5A) & 0xffff) - 0x8400;
        const int count = Word(b, plane + 0x60);
        if (first < 1 || count < 20 || count > 32 || first + count > 381) {
            continue;
        }
        int width = 0;
        if constexpr (Width != nullptr) {
            width = Width(b, plane);
        } else {
            width = Word(b, plane + 0x62);
        }
        if (width < (Width ? 20 : count)) {
            continue;
        }
        const int scroll = Word(b, plane);
        for (int i = 0; i < count; ++i) {
            const int n = first + i;
            const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
            if (x <= -16 || x > 0 || !(v[0x8200 + n] & 63) || (v[0x8200 + n] & 64) || v[0x8000 + n] != 0xfff) {
                continue;
            }
            const int left = (scroll + x + 8) / 16; // (the column on show at x)
            // A distant layer moves more slowly than the floor. Stop it at
            // its own ends, keeping both the live and hidden strips together.
            const int origin = x - left * 16;
            const int span = width * 16;
            // (a plane shown past its width goes round its map, and has no ends)
            const bool round = left + 20 > width;
            int shift = 0;
            if (!round && span >= NeoVideo::kWideWidth && origin <= 0 && origin + span >= NeoVideo::kWidth) {
                shift = std::clamp(origin, video.viewLeft + NeoVideo::kWideWidth - span, video.viewLeft) - origin;
                if (shift) {
                    std::fill_n(video.sceneOffset + first, count, shift);
                    video.shiftedScene = true;
                }
            }
            // The ring has the columns the game has loaded as it went (the plane's +70 and +72: from where to where, in
            // pixels), a few past the board's picture on the side it came from: the others' places in it have old ones.
            // Those are read from the plane's map, if most of the columns on show are in it as they are on show
            const int rows = Word(b, plane + 0x64), loadedTo = Word(b, plane + 0x70), loadedFrom = Word(b, plane + 0x72);
            const uint32_t map = static_cast<uint32_t>(Word(b, plane + 0x68) & 0xFFFF) << 16 | static_cast<uint32_t>(Word(b, plane + 0x6A) & 0xFFFF);
            const bool ranged = loadedTo - loadedFrom == count * 16 + 2;
            bool mapped = !Width && ranged && rows >= 1 && rows <= 32 && left >= 0 && left < width;
            const auto mapAt = [&](int column, int word) {
                return KofMapWord(b, map + 2 * static_cast<uint32_t>(column * rows * 2 + word));
            };
            int alike = 0;
            for (int dx = 0; mapped && dx < 20; ++dx) { // (some have pieces the game changes as they move)
                const int column = left + dx, source = (first + (i + dx) % count) * 64;
                int other = column < width ? 0 : 2;
                for (int word = 0; other < 2 && word < 2 * rows; ++word) {
                    other += mapAt(column, word) != v[source + word];
                }
                alike += other < 2;
            }
            mapped = alike >= 10;
            for (int dx = -6; dx <= 26; ++dx) {
                const int px = x + dx * 16;
                if (px >= 0 && px + 16 <= NeoVideo::kWidth) {
                    continue;
                }
                // (a sky no wider than the screen, which never moves, goes on as in a mirror)
                int from = left + dx;
                const bool mirrored = !round && (from < 0 || from >= width) && span == NeoVideo::kWidth && origin == 0;
                if (mirrored) {
                    from = from < 0 ? -1 - from : 2 * width - 1 - from;
                }
                if (!round && (from < 0 || from >= width)) {
                    continue;
                }
                const int source = first + (i + from - left + 2 * count) % count;
                auto &column = video.extra.emplace_back();
                column.anchor = n;
                column.x = px + shift;
                std::copy_n(&v[source * 64], 64, column.words);
                // (the last one loaded on each side may only be on its way to the video memory)
                if (mapped && from >= 0 && from < width && (from * 16 < loadedFrom + 32 || from * 16 + 16 > loadedTo - 32)) {
                    for (int word = 0; word < 64; ++word) {
                        column.words[word] = word < 2 * rows ? static_cast<uint16_t>(mapAt(from, word)) : uint16_t{0};
                    }
                }
                for (int row = 0; mirrored && row < 32; ++row) {
                    column.words[2 * row + 1] ^= 1;
                }
            }
            break;
        }
    }
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
