// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "guest.h"

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// The stages of Art of Fighting 1 and 2 in other games, and theirs in them (guest.h). The two fighters are at 109280 and
// 109380 (X where theirs is). The stage is 768 wide, and the picture's left edge goes on as one of them nears an edge of the
// picture by 64 pixels. The picture moves out as they part: a guest's stand near enough for it not to.
template<uint32_t X, uint32_t CameraX, uint32_t CameraY, uint32_t Zoom, int Down> guest::Stages AofStages() {
    guest::Stages t;
    // (the stage's palettes are from 20 on, the fighters' and all that is theirs from 80)
    t.scenery = [](int, uint8_t palette) { return palette < 0x80 || palette == 0xF2; };
    t.fighter = [](int, uint8_t palette) { return palette >= 0x80 && palette != 0xF2; };
    t.camera = [](const Board &b, guest::Camera &c) {
        const int zoom = Word(b, Zoom), seen = zoom > 0 ? 320 * 256 / zoom : 320;
        c = {std::clamp(Word(b, CameraX) + (seen - 320) / 2, 0, 448), 0, 448, zoom >= 0x100 ? std::max(0, Down - Word(b, CameraY)) : 0};
    };
    t.aim = [](Board &b, int x, int) {
        const guest::Stand at = guest::StandFor(Word(b, CameraX), x, 64, 256);
        SetWord(b, 0x109280 + X, static_cast<uint16_t>(at.one));
        SetWord(b, 0x109380 + X, static_cast<uint16_t>(at.two));
    };
    t.floor = 216;
    return t;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
