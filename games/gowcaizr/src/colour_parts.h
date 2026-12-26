// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Made by tools/colour_parts.py from a run of the model viewer: the palettes of a side's set each character's
// animations have, the most seen first, and the animation that shows each best (runtime/colour_parts.h).
#pragma once

#include "../../../runtime/colour_parts.h"

namespace neogecomp::gowcaizr {

inline const colours::Seen kColourParts = {
    {{0x00, 230}}, // Gowcaizer
    {{0x00, 201}}, // Captain Atlantis
    {{0x00, 136}}, // Karin
    {{0x00, 244}}, // Fudomaru
    {{0x00, 136}}, // Marion
    {{0x00, 230}, {0x01, 15}}, // Shaia
    {{0x00, 226}}, // Shen Long
    {{0x00, 235}}, // Kyosuke Shigure
    {{0x00, 136}}, // Hellstinger
    {{0x00, 136}}, // Brider
    {{0x00, 136}}, // Platonic Twins
    {{0x00, 128}}, // Ohga
    {{0x00, 1}}, // Galstan
};

} // namespace neogecomp::gowcaizr
