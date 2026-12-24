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

// A plane that is in VRAM in full, Count columns from sprite First, the visible ones chained: all of it drawn. Its left end,
// and its width as shown (0 where it isn't). Of two planes, the one with the lower sprites goes first.
struct PlaneSpan {
    int left = 0, width = 0, rows = 0;
};
inline PlaneSpan WholePlane(NeoVideo &video, int First, int Count, int leastRows = 32) {
    const auto &v = video.s.vram;
    for (int n = First; n < First + Count; ++n) {
        const int pos = v[0x8200 + n], rows = pos & 63;
        if ((pos & 64) || rows < leastRows || !(v[0x8201 + n] & 64)) {
            continue;
        }
        const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
        const int scale = (v[0x8000 + n] & 255) + 1;
        const int origin = x - (n - First) * scale / 16;
        video.layers.push_back({First, Count, origin, (512 - (pos >> 7)) & 511, rows, scale, scale - 1});
        return {origin, Count * scale / 16, rows};
    }
    return {};
}
template<int First, int Count> PlaneSpan WholePlane(NeoVideo &video) {
    return WholePlane(video, First, Count);
}

// The view kept on a plane as wide as it, or in the middle of a narrower one
inline void ViewOn(NeoVideo &video, PlaneSpan plane) {
    if (plane.width >= NeoVideo::kWideWidth) {
        video.viewLeft = std::clamp(-NeoVideo::kMargin, plane.left, plane.left + plane.width - NeoVideo::kWideWidth);
    }
}

// The back plane scrolls more slowly and the 640-pixel floor
// shrinks with the fighters. Both retain all their strips in VRAM, the
// floor's 40 right after the back plane's (Back of them, or as many as the word at BackAt says, 30 or 40 by the
// stage; none in the first game). A plane may be a low one, and the second one in front of the floor's own.
template<int Back, uint32_t BackAt = 0> void SamshoStage(Board &b) {
    auto &video = b.video;
    video.shiftedScene = false;
    std::fill_n(video.sceneOffset, 381, 0);
    if constexpr (Back) {
        const int back = BackAt ? Word(b, BackAt) : Back;
        if (back == 30 || back == 40) {
            const PlaneSpan first = WholePlane(video, 1, back, 1), second = WholePlane(video, 1 + back, 40, 1);
            ViewOn(video, second.rows < 32 && first.rows >= 32 ? first : second);
        }
    } else {
        ViewOn(video, WholePlane<1, 40>(video));
    }
}

} // namespace neogecomp::fight
