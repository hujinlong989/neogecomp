// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ironclad: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x22, "opening", "Opening"},
        {0x23, "untitled_23", "Untitled (loops every 71 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 67 seconds, 24)"},
        {0x25, "cavern", "The cavern"},
        {0x26, "clouds", "Above the clouds"},
        {0x27, "untitled_27", "Untitled (loops every 46 seconds, 27)"},
        {0x28, "oil_field", "The oil field"},
        {0x29, "sea", "The sea"},
        {0x2A, "ruined_town", "The ruined town"},
        {0x2B, "untitled_2b", "Untitled (loops every 54 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (32 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 57 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 85 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 110 seconds, 2F)"},
        {0x32, "untitled_32", "Untitled (loops every 8 seconds, 32)"},
        {0x36, "untitled_36", "Untitled (loops every 53 seconds, 36)"},
        {0x38, "untitled_38", "Untitled (0 seconds, 38)", true},
        {0x3A, "course_map", "The course map"},
        {0x40, "burning_city", "The burning city"},
        {0x41, "forest", "The forest"},
        {0x42, "untitled_42", "Untitled (loops every 62 seconds, 42)"},
        {0x43, "untitled_43", "Untitled (over a minute, 43)"},
        {0x44, "night_city", "The city at night"},
        {0x45, "untitled_45", "Untitled (over a minute, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 142 seconds, 46)"},
        {0x5D, "untitled_5d", "Untitled (3 seconds, 5D)", true},
        {0x5F, "untitled_5f", "Untitled (2 seconds, 5F)", true},
    };
}

} // namespace neogecomp
