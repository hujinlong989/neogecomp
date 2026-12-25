// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "native68k.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// Noise Factory writes both wall positions from the same register. The
// second store must also undo the adjustment made before the first.
template<uint32_t Stage, bool right> bool NoiseWall(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        const int x = Word(b, Stage + 4);
        const int left = std::clamp(x, 0, NeoVideo::kMargin);
        const int room = std::clamp(Word(b, Stage) - 320 - x, 0, NeoVideo::kMargin);
        c.d[0] += right ? left + room : -left;
    }
    return false;
}

// Each descriptor points at a column-major map. Match the leading visible
// column to the live tile data to follow parallax, camera shake and Y scroll.
template<uint32_t Stage, uint32_t Maps, int stride> void NoiseStage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    const auto &rom = b.program;
    const int camera = Word(b, Stage + 4);
    constexpr int margin = NeoVideo::kMargin;
    video.viewLeft = -margin + std::clamp(Word(b, Stage) - 320 - camera, 0, margin) - std::clamp(camera, 0, margin);
    std::fill_n(video.sceneOffset, 381, 0);
    video.shiftedScene = false;
    auto word = [&](uint32_t p) { return rom[p] << 8 | rom[p + 1]; };
    for (int n = 1; n < 381; ++n) {
        const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
        const int pos = v[0x8200 + n], y = (512 - (pos >> 7)) & 511, rows = pos & 63;
        if (pos & 64) {
            continue;
        }
        if ((y == 16 && (x == 0 || x == 272) && (rows == 2 || rows == 3)) ||
            (y == 48 && (x == 8 || x == 280) && rows == 1)) {
            video.sceneOffset[n] = video.viewLeft + margin;
        }
        if (x <= -16 || x >= 320 || (x > 0 && !(v[0x8201 + n] & 64)) || rows < 4 || rows > 32 || v[0x8000 + n] != 0xfff) {
            continue;
        }
        // (a stage of Matrimelee's may have a fifth, its floor)
        for (uint32_t p = Maps; p < Maps + (stride == 10 ? 5 : 4) * stride; p += stride) {
            uint32_t map = (Word(b, p) & 255) << 16 | (Word(b, p + 2) & 65535);
            if (map >= 0x200000 && map < 0x300000) {
                map -= 0x100000;
            }
            if (!map || map + 4 > rom.size()) {
                continue;
            }
            const int w = word(map), h = word(map + 2);
            if (w < 1 || (x > 0 && w >= 26) || w > 128 || h < rows || h > 64 || map + 4 + w * h * 4 > rom.size()) {
                continue;
            }
            map += 4;
            int best = -1, distance = 65536;
            for (int i = 0; i < w * h; ++i) {
                if (i % h + rows > h || word(map + 4 * i) != v[n * 64]) {
                    continue;
                }
                const int delta = std::abs(i / h * 16 - camera * (w * 16 - 320) / std::max(1, Word(b, Stage) - 320));
                if (delta >= distance) {
                    continue;
                }
                int k = 1;
                while (k < rows && word(map + 4 * (i + k)) == v[n * 64 + 2 * k]) {
                    ++k;
                }
                if (k == rows || (stride == 10 && n <= 32 && k >= 4)) {
                    best = i;
                    distance = delta;
                }
            }
            if (best < 0) {
                continue;
            }
            const int origin = x - best / h * 16;
            // Small objects such as the speakers end in the middle of
            // the stage. Only stop full-width planes at their map edges.
            const int shift = w < 26 ? 0 :
                std::clamp(origin, video.viewLeft + NeoVideo::kWideWidth - w * 16, video.viewLeft) - origin;
            video.shiftedScene |= shift != 0;
            video.sceneOffset[n] = shift;
            for (int j = 0; j < w; ++j) {
                const int px = origin + j * 16;
                if (px + shift + 16 <= video.viewLeft || px + shift >= video.viewLeft + NeoVideo::kWideWidth) {
                    continue;
                }
                if (px >= x && px < 320) {
                    // Matrimelee's back plane uses unchained columns in a ring.
                    if (n <= 32 && stride == 10) {
                        video.sceneOffset[1 + (n - 1 + (px - x) / 16) % 32] = shift;
                    }
                    continue;
                }
                auto &col = video.extra.emplace_back();
                col.anchor = n;
                col.x = px + shift;
                // The video screen changes tiles inside an otherwise
                // static map. Prefer the live ring when its ends still
                // identify this column, even if the middle has changed.
                const int slot = 1 + ((n - 1 + j - best / h + 128) % 32);
                const uint32_t at = map + 4 * (j * h + best % h);
                if (stride == 10 && n <= 32 && v[64 * slot] == word(at) &&
                    v[64 * slot + (rows - 1) * 2] == word(at + (rows - 1) * 4)) {
                    std::copy_n(&v[64 * slot], 64, col.words);
                    continue;
                }
                for (int k = 0; k < rows * 2; ++k) {
                    col.words[k] = word(at + 2 * k);
                }
            }
            break;
        }
    }
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
