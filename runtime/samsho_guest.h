// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "guest.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// The stages of Samurai Shodown III, IV, V and V Special in other games, and theirs in them (guest.h). The two fighters' blocks
// are at Blocks, a long each, their X at +2E (III: +24, and there the camera follows the middle of the
// two: Middle). The camera moves out as they part: its place is then given as the picture's middle
// has it, and of a guest they stand near enough for it to stay in.
template<uint32_t Blocks, uint32_t CameraLeft, uint32_t CameraY, uint32_t ZoomX, uint32_t X = 0x2E, bool Middle = false> guest::Stages SamshoStages() {
    guest::Stages t;
    // (as the model viewer has it: the stage's palettes from C0 on, the fighters' and what is theirs from 80, their shadows 20)
    t.scenery = [](int, uint8_t palette) { return palette >= 0xC0; };
    t.fighter = [](int, uint8_t palette) { return palette >= 0x80 && palette < 0xC0; };
    t.camera = [](const Board &b, guest::Camera &c) {
        const int seen = 320 * 256 / (Byte(b, ZoomX) + 1);
        c = {std::clamp(Word(b, CameraLeft) + (seen - 320) / 2, 0, 320), 0, 320, std::max(0, -Word(b, CameraY))};
    };
    t.aim = [](Board &b, int x, int) {
        const guest::Stand at = guest::StandFor(Middle ? x : Word(b, CameraLeft), x, 80, 240);
        for (int p = 0; p < 2; p++) {
            const uint32_t place = Blocks + 4 * static_cast<uint32_t>(p);
            const uint32_t block = static_cast<uint32_t>(Word(b, place) & 0xFFFF) << 16 | static_cast<uint32_t>(Word(b, place + 2) & 0xFFFF);
            if (block >= 0x100000 && block < 0x108000) {
                SetWord(b, block + X, static_cast<uint16_t>(p ? at.two : at.one));
            }
        }
    };
    t.allTheWay = true;
    t.floor = 208;
    return t;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
