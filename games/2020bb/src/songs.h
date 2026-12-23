// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// 2020 Super Baseball: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x22, "match", "The match begins"},
        {0x25, "untitled_25", "Untitled (loops every 8 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (1 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (5 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (4 seconds, 28)", true},
        {0x29, "untitled_29", "Untitled (1 seconds, 29)", true},
        {0x2B, "untitled_2b", "Untitled (6 seconds, 2B)", true},
        {0x2C, "untitled_2c", "Untitled (3 seconds, 2C)", true},
        {0x2D, "play_2", "The match (1)"},
        {0x2E, "opening", "Opening", true},
        {0x2F, "team", "The teams", true},
        {0x30, "play_1", "At bat (1)"},
        {0x31, "play_4", "Between plays", true},
        {0x32, "untitled_32", "Untitled (5 seconds, 32)", true},
        {0x33, "untitled_33", "Untitled (9 seconds, 33)", true},
        {0x34, "league", "Choosing a league"},
        {0x35, "untitled_35", "Untitled (4 seconds, 35)", true},
        {0x36, "untitled_36", "Untitled (loops every 8 seconds, 36)"},
        {0x38, "untitled_38", "Untitled (loops every 6 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 5 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 4 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 12 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (11 seconds, 3C)", true},
        {0x3D, "untitled_3d", "Untitled (loops every 48 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (loops every 25 seconds, 3E)"},
        {0x3F, "rules", "The rules", true},
        {0x46, "untitled_46", "Untitled (loops every 48 seconds, 46)"},
        {0x47, "play_5", "The match (2)"},
        {0x48, "play_6", "Between innings (1)", true},
        {0x49, "play_7", "Between innings (2)", true},
        {0x4A, "play_3", "At bat (2)"},
        {0x4B, "untitled_4b", "Untitled (loops every 9 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 22 seconds, 4C)"},
        {0x50, "untitled_50", "Untitled (loops every 32 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (loops every 8 seconds, 51)"},
        {0x52, "untitled_52", "Untitled (5 seconds, 52)", true},
        {0x53, "untitled_53", "Untitled (5 seconds, 53)", true},
        {0x54, "untitled_54", "Untitled (5 seconds, 54)", true},
        {0x55, "untitled_55", "Untitled (loops every 8 seconds, 55)"},
        {0x56, "untitled_56", "Untitled (loops every 3 seconds, 56)"},
        {0x57, "untitled_57", "Untitled (loops every 7 seconds, 57)"},
        {0x58, "untitled_58", "Untitled (7 seconds, 58)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
