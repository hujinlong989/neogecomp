// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Made by tools/colour_parts.py from a run of the model viewer: the board's palettes each character's
// animations have, the most seen first, and the animation that shows each best (runtime/colour_parts.h).
#pragma once

#include "../../../runtime/colour_parts.h"

namespace neogecomp::g3countb {

inline const colours::Seen kColourParts = {
    {{0x10, 83}}, // Terry Rogers
    {{0x11, 151}}, // Roy Wilson
    {{0x12, 147}}, // The Red Dragon
    {{0x13, 149}, {0x18, 149}}, // The Gandhara
    {{0x14, 25}}, // Leo Bradley
    {{0x15, 3}}, // Big Bomberder
    {{0x15, 3}}, // Gochack Bigbomb
    {{0x16, 145}}, // Blubber Man
    {{0x16, 145}}, // Blues Hablam
    {{0x17, 17}}, // Master Barnes
};

} // namespace neogecomp::g3countb
