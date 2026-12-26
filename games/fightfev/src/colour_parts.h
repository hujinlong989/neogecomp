// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Made by tools/colour_parts.py from a run of the model viewer: the board's palettes each character's
// animations have, the most seen first, and the animation that shows each best (runtime/colour_parts.h).
#pragma once

#include "../../../runtime/colour_parts.h"

namespace neogecomp::fightfev {

inline const colours::Seen kColourParts = {
    {{0x1E, 52}}, // Han Baedal
    {{0x22, 52}}, // Miyuki
    {{0x26, 69}}, // Rophen Heimer
    {{0x2A, 11}}, // Golrio
    {{0x2E, 8}}, // Nick Commando
    {{0x32, 8}}, // Chintao
    {{0x36, 52}}, // Kim Hoon
    {{0x3A, 12}}, // Master Taekuk
    {{0x16, 69}}, // Magic Dunker
    {{0x1A, 70}}, // Karate Kenji
};

} // namespace neogecomp::fightfev
