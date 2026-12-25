// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once
#include "one_game.h"

// Widescreen in games that keep the picture's edges in the stage, or the walls made from them, as words in work RAM: moved
// out in the wider arena as the game has just made them.

#include "fight.h"
#include "native68k.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// How much further the wider picture shows each side, in the stage's own pixels, `scale` 256 where it is shown whole
struct EdgeRoom {
    int left, right;
};
inline EdgeRoom RoomBeyond(int left, int right, int end, int scale) {
    const int margin = NeoVideo::kMargin * 256 / std::max(scale, 1);
    return {std::clamp(left, 0, margin), std::clamp(end - right, 0, margin)};
}

// The edges themselves; the zoom a byte, 255 whole
template<uint32_t Left, uint32_t Right, uint32_t Zoom, int End> bool WideEdges(M68K &c) {
    auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        const int left = Word(b, Left), right = Word(b, Right);
        const EdgeRoom room = RoomBeyond(left, right, End, Byte(b, Zoom) + 1);
        SetWord(b, Left, static_cast<uint16_t>(left - room.left));
        SetWord(b, Right, static_cast<uint16_t>(right + room.right));
    }
    return false;
}

// The first two Art of Fighting games: six words, the picture's left edge, the wall and where a fighter is near it, the same
// on the right; the zoom a word, 256 whole
template<uint32_t Words, uint32_t Zoom, int End> bool WideWalls(M68K &c) {
    auto &b = static_cast<Board &>(c.bus);
    if (WideArena(b)) {
        const EdgeRoom room = RoomBeyond(Word(b, Words), Word(b, Words + 10), End, Word(b, Zoom));
        for (uint32_t at : {Words + 2, Words + 4}) {
            SetWord(b, at, static_cast<uint16_t>(Word(b, at) - room.left));
        }
        for (uint32_t at : {Words + 6, Words + 8}) {
            SetWord(b, at, static_cast<uint16_t>(Word(b, at) + room.right));
        }
    }
    return false;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
