// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "guest.h"

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

// The stages of Fatal Fury 2 to Real Bout Fatal Fury 2 in other games, and theirs in them (guest.h), but for the palettes and
// how far the camera goes: the stage's object at Stage (+20 its X, +28 how far up it is), the fighters' at One and 100 after it.
// The camera follows a fighter who comes nearer the picture's edge than Left, or further from its left one than Right; from
// Fatal Fury 3 on it takes its time, a pixel and a half a frame, so there it is put at its place itself (Glides: its X).
template<uint32_t One, uint32_t Stage, uint32_t Camera, int Left, int Right, uint32_t Glides = 0> guest::Stages FuryStages() {
    guest::Stages t;
    t.aim = [](Board &b, int x, int) {
        if (Glides) {
            SetWord(b, Glides, static_cast<uint16_t>(x));
            SetWord(b, Camera, static_cast<uint16_t>(x));
        }
        const guest::Stand at = guest::StandFor(Word(b, Camera), x, Left, Right);
        SetWord(b, One + 0x20, static_cast<uint16_t>(at.one));
        SetWord(b, One + 0x120, static_cast<uint16_t>(at.two));
    };
    t.floor = 208;
    return t;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
