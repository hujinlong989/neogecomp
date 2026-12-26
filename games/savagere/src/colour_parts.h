// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Made by tools/colour_parts.py from a run of the model viewer: the palettes of a side's set each character's
// animations have, the most seen first, and the animation that shows each best (runtime/colour_parts.h).
#pragma once

#include "../../../runtime/colour_parts.h"

namespace neogecomp::savagere {

inline const colours::Seen kColourParts = {
    {{0x00, 137}, {0x01, 224}, {0x0F, 244}, {0x0A, 141}, {0x0B, 138}, {0x09, 161}}, // Hayate
    {{0x00, 49}, {0x01, 218}, {0x08, 162}, {0x09, 244}, {0x0F, 226}, {0x0B, 137}, {0x0A, 143}}, // Eagle
    {{0x00, 48}, {0x08, 163}, {0x01, 124}, {0x0B, 141}, {0x0F, 137}, {0x0D, 157}, {0x09, 243}, {0x0A, 137}, {0x0E, 130}, {0x0C, 141}}, // Gozu
    {{0x00, 136}, {0x08, 163}, {0x01, 124}, {0x0D, 157}, {0x0F, 137}, {0x0B, 142}, {0x09, 243}, {0x0A, 137}, {0x0E, 130}}, // Mezu
    {{0x00, 4}, {0x01, 0}, {0x0E, 237}, {0x0D, 240}, {0x08, 252}, {0x0F, 124}, {0x09, 229}, {0x0B, 247}, {0x0A, 129}}, // Carol
    {{0x00, 300}, {0x01, 287}, {0x09, 240}, {0x0B, 170}, {0x0C, 137}, {0x0D, 157}, {0x0F, 228}, {0x0A, 140}, {0x08, 129}}, // Nicola
    {{0x00, 48}, {0x01, 124}, {0x0C, 136}, {0x09, 163}, {0x0B, 157}, {0x0D, 225}, {0x0A, 145}, {0x0E, 292}}, // Joker
    {{0x00, 145}, {0x01, 124}, {0x0A, 152}, {0x0C, 154}, {0x0D, 165}, {0x08, 148}, {0x0B, 156}, {0x09, 137}}, // Chung
    {{0x00, 40}, {0x01, 183}, {0x0A, 145}, {0x0C, 162}, {0x0D, 243}, {0x08, 129}, {0x0F, 228}}, // Gordon
    {{0x00, 50}, {0x0D, 169}, {0x01, 224}, {0x0B, 167}, {0x0F, 228}, {0x0A, 130}, {0x0C, 145}}, // King Lion
    {{0x00, 306}, {0x0D, 169}, {0x01, 224}, {0x0B, 167}, {0x0F, 228}, {0x0A, 130}, {0x0C, 99}, {0x0E, 304}}, // King Lion, the boss
    {{0x0A, 145}, {0x0B, 124}, {0x0C, 154}, {0x00, 294}, {0x0D, 165}, {0x08, 148}, {0x01, 287}, {0x09, 137}}, // Chung, grown
};

} // namespace neogecomp::savagere
