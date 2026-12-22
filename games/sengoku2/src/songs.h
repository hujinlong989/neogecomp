// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Sengoku 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "first_area", "First Area"},
        {0x22, "third_area", "Third Area"},
        {0x23, "untitled_23", "Untitled (loops every 59 seconds, 23)"},
        {0x26, "second_area", "Second Area"},
        {0x27, "untitled_27", "Untitled (loops every 39 seconds, 27)"},
        {0x2A, "untitled_2a", "Untitled (loops every 54 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 73 seconds, 2B)"},
        {0x2C, "fourth_area", "Fourth Area"},
        {0x2D, "untitled_2d", "Untitled (over a minute, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 53 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 4 seconds, 2F)"},
        {0x30, "clear", "Area clear", true},
        {0x31, "last_clear", "Last area clear", true},
        {0x32, "untitled_32", "Untitled (27 seconds, 32)"},
        {0x33, "next_area", "To the next area"},
        {0x34, "castle", "To the Demon Castle"},
        {0x35, "mission", "The mission", true},
        {0x36, "untitled_36", "Untitled (loops every 31 seconds, 36)"},
        {0x38, "untitled_38", "Untitled (loops every 63 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 63 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 63 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 31 seconds, 3B)"},
        {0x3C, "opening", "Opening"},
        {0x3D, "untitled_3d", "Untitled (loops every 57 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (loops every 47 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (loops every 43 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (11 seconds, 40)", true},
        {0x41, "credits", "Credits"},
        {0x42, "game_over", "Game over", true},
        {0x43, "untitled_43", "Untitled (31 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (38 seconds, 44)"},
        {0x47, "untitled_47", "Untitled (15 seconds, 47)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
