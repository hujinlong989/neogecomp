// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Made by tools/colour_parts.py from a run of the model viewer: the palettes of a side's set each character's
// animations have, the most seen first, and the animation that shows each best (runtime/colour_parts.h).
#pragma once

#include "../../../runtime/colour_parts.h"

namespace neogecomp::ninjamas {

inline const colours::Seen kColourParts = {
    {{0x00, 110}, {0x07, 627}, {0x06, 627}}, // Sasuke
    {{0x00, 518}, {0x06, 585}, {0x07, 585}}, // Kamui
    {{0x00, 110}, {0x06, 635}, {0x07, 635}}, // Raiga
    {{0x00, 614}, {0x07, 627}, {0x06, 627}}, // Tenho
    {{0x00, 1583}, {0x06, 610}, {0x07, 610}}, // Karasu
    {{0x00, 518}, {0x07, 627}, {0x06, 627}}, // Houoh
    {{0x00, 513}, {0x07, 627}, {0x06, 627}}, // Natsume
    {{0x00, 616}, {0x07, 531}, {0x06, 612}}, // Goemon
    {{0x00, 1037}, {0x06, 515}, {0x07, 513}}, // Unzen
    {{0x00, 1542}, {0x07, 532}, {0x06, 532}}, // Kasumi
    {{0x00, 110}, {0x07, 627}, {0x06, 627}}, // Ranmaru
    {{0x00, 121}, {0x07, 112}, {0x06, 112}}, // Nobunaga
};

} // namespace neogecomp::ninjamas
