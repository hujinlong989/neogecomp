// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "guest.h"

#include <algorithm>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// The stages of Noise Factory's Matrimelee and Rage of the Dragons in other games, and theirs in them (guest.h). Stage: the
// stage's width, its height after it, the picture's left edge at +4 (+C) and its top at +4 more; it goes from 8 to 328 from the
// stage's right end, and its top is 240 above the stage's bottom at the lowest. One and Two: where the fighters' X are.
template<uint32_t Stage, uint32_t Left, uint32_t One, uint32_t Two> guest::Stages NoiseStages() {
    guest::Stages t;
    // (the fighters', what is theirs and the panel's palettes are up to 6F, the stage's from 70 on)
    t.scenery = [](int, uint8_t palette) { return palette >= 0x70; };
    t.fighter = [](int, uint8_t palette) { return palette >= 0x10 && palette < 0x70; };
    t.camera = [](const Board &b, guest::Camera &c) {
        const int width = Word(b, Stage);
        const bool still = width < 336; // (one as wide as the picture: at its middle)
        c = {Word(b, Left), still ? Word(b, Left) : 8, still ? Word(b, Left) : width - 328, std::max(0, Word(b, Stage + 2) - 240 - Word(b, Left + 4))};
    };
    t.aim = [](Board &b, int x, int) {
        // (the camera goes a fifth of the way a frame to the middle of the two)
        const int middle = x + 160 + (x - Word(b, Left)) * 4;
        SetWord(b, One, static_cast<uint16_t>(middle - 30));
        SetWord(b, Two, static_cast<uint16_t>(middle + 30));
    };
    t.floor = 220;
    return t;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
