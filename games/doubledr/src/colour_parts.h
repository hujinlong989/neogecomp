// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Made by tools/colour_parts.py from a run of the model viewer: the board's palettes each character's
// animations have, the most seen first, and the animation that shows each best (runtime/colour_parts.h).
#pragma once

#include "../../../runtime/colour_parts.h"

namespace neogecomp::doubledr {

inline const colours::Seen kColourParts = {
    {{0x12, 81}}, // Billy
    {{0x12, 90}}, // Billy, transformed
    {{0x13, 81}}, // Jimmy
    {{0x13, 90}}, // Jimmy, transformed
    {{0x14, 43}}, // Marian
    {{0x15, 99}}, // Abobo
    {{0x17, 98}}, // Amon
    {{0x1B, 100}}, // Eddie
    {{0x16, 30}}, // Rebecca
    {{0x1C, 99}}, // Dulton
    {{0x18, 35}}, // Cheng-Fu
    {{0x1D, 87}}, // Burnov
    {{0x19, 31}}, // Duke
    {{0x1A, 100}}, // Shuko
};

} // namespace neogecomp::doubledr
