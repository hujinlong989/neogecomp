// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Galaxy Fight: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (0 seconds, 20)", true},
        {0x22, "streets", "The night streets (vs. fights)"},
        {0x23, "untitled_23", "Untitled (15 seconds, 23)"},
        {0x24, "select", "Player select"},
        {0x26, "untitled_26", "Untitled (loops every 7 seconds, 26)"},
        {0x27, "alvan", "Alvan"},
        {0x28, "untitled_28", "Untitled (loops every 3 seconds, 28)"},
        {0x29, "g_done", "G. Done"},
        {0x2A, "untitled_2a", "Untitled (loops every 7 seconds, 2A)"},
        {0x2B, "roomi", "Roomi"},
        {0x2D, "before_juri", "Before Juri's fight"},
        {0x2E, "juri", "Juri"},
        {0x30, "untitled_30", "Untitled (144 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 54 seconds, 31)"},
        {0x33, "untitled_33", "Untitled (loops every 3 seconds, 33)"},
        {0x34, "musafar", "Musafar"},
        {0x35, "before_gunter", "Before Gunter's fight"},
        {0x36, "gunter", "Gunter"},
        {0x37, "untitled_37", "Untitled (loops every 5 seconds, 37)"},
        {0x38, "rolf", "Rolf"},
        {0x3A, "untitled_3a", "Untitled (loops every 12 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 52 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (loops every 15 seconds, 3C)"},
        {0x3D, "kazuma", "Kazuma"},
        {0x3E, "untitled_3e", "Untitled (loops every 8 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (loops every 45 seconds, 3F)"},
        {0x41, "untitled_41", "Untitled (10 seconds, 41)", true},
        {0x42, "untitled_42", "Untitled (2 seconds, 42)", true},
        {0x43, "untitled_43", "Untitled (loops every 32 seconds, 43)"},
        {0x45, "untitled_45", "Untitled (loops every 5 seconds, 45)"},
        {0x47, "untitled_47", "Untitled (loops every 46 seconds, 47)"},
        {0x49, "untitled_49", "Untitled (loops every 16 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (83 seconds, 4A)"},
        {0x4C, "untitled_4c", "Untitled (loops every 19 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (loops every 34 seconds, 4D)"},
        {0x50, "untitled_50", "Untitled (112 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (loops every 5 seconds, 51)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
