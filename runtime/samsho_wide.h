// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "fight.h"
#include "native68k.h"

#include <algorithm>

namespace neogecomp::fight {

// The Samurai Shodowns' walls and scenery.

// IV, V and V Special: one engine, its work RAM laid out alike. D1 holds the edge of the picture in the
// stage as a fighter is stopped at it. Convert the new screen space into world units after zoom.
template<uint32_t ZoomX, bool right> bool SamshoWall(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        const int margin = NeoVideo::kMargin * 256 / (Byte(b, ZoomX) + 1);
        const int edge = static_cast<int>(c.d[1] & 65535);
        c.d[1] += right ? std::clamp(640 - edge, 0, margin) : -std::clamp(edge, 0, margin);
    }
    return false;
}

// The first two games: D1 is the distance from the middle of the picture, after zoom, and D2 the side (1 left). Zoom
// pivots around the camera's X. The map starts at -camera before scaling, twice that distance from the pivot, so each end
// loses twice the zoom's part.
template<uint32_t CameraX, uint32_t Zoom> bool SamshoPivotWall(M68K &c) {
    const auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        const int camera = Word(b, CameraX), out = (Word(b, Zoom) >> 4) & 255;
        const int room = (c.d[2] & 0xFFFF) == 1 ? camera : 320 - camera;
        c.d[1] -= std::clamp(room * (256 - 2 * out) / 256, 0, NeoVideo::kMargin);
    }
    return false;
}

// The back plane scrolls more slowly and the 640-pixel floor
// shrinks with the fighters. Both retain all their strips in VRAM, the
// floor's 40 right after the back plane's (30 in IV, 40 in V; none in the first).
template<int Back> void SamshoStage(Board &b) {
    auto &video = b.video;
    const auto &v = video.s.vram;
    video.shiftedScene = false;
    std::fill_n(video.sceneOffset, 381, 0);
    constexpr int floor = 1 + Back;
    for (int first = Back ? 1 : floor; first <= floor; first += Back ? Back : 1) {
        const int count = first == floor ? 40 : Back;
        for (int n = first; n < first + count; ++n) {
            const int pos = v[0x8200 + n], rows = pos & 63;
            if ((pos & 64) || rows < 32 || !(v[0x8201 + n] & 64)) {
                continue;
            }
            const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
            const int scale = (v[0x8000 + n] & 255) + 1;
            const int origin = x - (n - first) * scale / 16;
            video.layers.push_back({first, count, origin, (512 - (pos >> 7)) & 511, rows, scale, scale - 1});
            if (first == floor && count * scale / 16 >= NeoVideo::kWideWidth) {
                video.viewLeft = std::clamp(-NeoVideo::kMargin, origin, origin + count * scale / 16 - NeoVideo::kWideWidth);
            }
            break;
        }
    }
}

} // namespace neogecomp::fight
