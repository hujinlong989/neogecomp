// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Ultimate 11: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (10 seconds, 21)", true},
        {0x22, "untitled_22", "Untitled (11 seconds, 22)", true},
        {0x23, "untitled_23", "Untitled (19 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (11 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (18 seconds, 25)"},
        {0x26, "best_players", "Best players"},
        {0x27, "untitled_27", "Untitled (14 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (13 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (13 seconds, 29)", true},
        {0x2A, "untitled_2a", "Untitled (20 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (23 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (15 seconds, 2C)"},
        {0x2D, "opening", "Opening"},
        {0x2E, "menus", "Choosing the area, championship and team"},
        {0x2F, "untitled_2f", "Untitled (23 seconds, 2F)"},
        {0x30, "kick_off", "Kick-off"},
        {0x31, "match_1", "Match (1)"},
        {0x32, "match_2", "Match (2)"},
        {0x33, "untitled_33", "Untitled (loops every 94 seconds, 33)"},
        {0x34, "match_3", "Match (3)"},
        {0x35, "match_4", "Match (4)"},
        {0x36, "match_5", "Match (5)"},
        {0x37, "match_6", "Match (6)"},
        {0x38, "untitled_38", "Untitled (loops every 15 seconds, 38)"},
        {0x39, "match_7", "Match (7)"},
        {0x3A, "match_8", "Match (8)"},
        {0x3B, "goal", "Goal", true},
        {0x40, "match_over", "Match over", true},
        {0x41, "game_over", "Game over", true},
        {0x42, "entrance", "The teams come out", true},
        {0x43, "untitled_43", "Untitled (6 seconds, 43)", true},
        {0x44, "untitled_44", "Untitled (loops every 120 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (loops every 12 seconds, 45)"},
    };
}

} // namespace neogecomp
