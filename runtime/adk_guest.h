// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "guest.h"

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// The stages of ADK's World Heroes games in other games, and theirs in them (guest.h). The two fighters are at 100000 and
// 100100, X at +2: 128 to a pixel, from 128 pixels left of the picture on, so that they go back as the camera goes on. It
// goes on by as much as one of them is nearer an edge than 80 pixels, but for a most a frame that a fighter's walk needs; a
// guest's is to go as far as the game's camera has gone. Its program is its own copy, so there the branch that the most hangs
// on (LeftMost, RightMost: a bcs) is always taken. In the first game (Middle) it goes on as the middle of the two is more than a
// pixel from the picture's, 48 pixels added to each one's X.
template<uint32_t Camera, int Low, int High, uint32_t LeftMost, uint32_t RightMost, uint8_t Scenery = 0x80, bool Middle = false> guest::Stages AdkStages() {
    guest::Stages t;
    // (the characters' palettes are their own, from 10 on; the shadows' and the sparks' are among them)
    t.scenery = [](int, uint8_t palette) { return palette >= Scenery; };
    t.fighter = [](int, uint8_t palette) { return palette >= 0x10 && palette < Scenery; };
    t.camera = [](const Board &b, guest::Camera &c) { c = {Word(b, Camera), Low, High, 0}; };
    t.aim = [](Board &b, int x, int) {
        for (uint32_t at : {LeftMost, RightMost}) {
            if (at < b.program.size() && b.program[at] == 0x65) {
                b.program[at] = 0x60;
            }
        }
        const int camera = Word(b, Camera);
        guest::Stand at = guest::StandFor(camera, x, 80, 240);
        if (Middle) {
            const int middle = x + 160 + (x > camera) - (x < camera);
            at = {middle - 48 - 30, middle - 48 + 30};
        }
        SetWord(b, 0x100002, static_cast<uint16_t>((at.one - camera + 128) * 128));
        SetWord(b, 0x100102, static_cast<uint16_t>((at.two - camera + 128) * 128));
        if (Middle) {
            // (standing still they go with the floor's line they are on, whose slide is their X then: not on one)
            SetByte(b, 0x10003E, 0xFF);
            SetByte(b, 0x10013E, 0xFF);
        }
    };
    t.allTheWay = true;
    t.floor = 208;
    return t;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
