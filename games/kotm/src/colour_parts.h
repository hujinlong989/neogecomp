// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Made by tools/colour_parts.py from a run of the model viewer: the board's palettes each character's
// animations have, the most seen first, and the animation that shows each best (runtime/colour_parts.h).
#pragma once

#include "../../../runtime/colour_parts.h"

namespace neogecomp::kotm {

inline const colours::Seen kColourParts = {
    {{0x16, 32}}, // Woo
    {{0x10, 32}}, // Geon
    {{0x1C, 32}}, // Beetle Mania
    {{0x28, 32}}, // Rocky
    {{0x2E, 32}}, // Poison Ghost
    {{0x22, 32}}, // Astro Guy
};

} // namespace neogecomp::kotm
