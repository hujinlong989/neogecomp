// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Super Spy: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (7 seconds, 20)", true},
        {0x22, "untitled_22", "Untitled (loops every 67 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 4 seconds, 23)"},
        {0x25, "untitled_25", "Untitled (loops every 35 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 120 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 50 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 50 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (16 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (21 seconds, 2A)"},
        {0x2B, "demonstration", "Demonstration"},
        {0x2C, "opening", "Opening"},
        {0x2D, "untitled_2d", "Untitled (loops every 25 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 40 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 40 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 8 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 59 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 59 seconds, 32)"},
        {0x36, "building", "The building"},
        {0x39, "untitled_39", "Untitled (loops every 7 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 120 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 21 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (loops every 67 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (15 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (loops every 4 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (19 seconds, 3F)"},
    };
}

} // namespace neogecomp
