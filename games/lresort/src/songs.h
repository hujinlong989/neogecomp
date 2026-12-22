// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Last Resort: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is named for where
// the game asks for it (its table of stages' and bosses' songs, 02F654, and playing it with the sound commands logged). One
// whose place is not known is listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x25, "boss_2", "Stage 2's boss"},
        {0x2B, "stage_2", "Stage 2"},
        {0x2C, "stage_1", "Stage 1"},
        {0x32, "stage_3", "Stage 3"},
        {0x33, "stage_4", "Stage 4"},
        {0x34, "stage_5", "Stage 5"},
        {0x35, "ending", "Ending"},
        {0x36, "continue", "Continue", true},
        {0x37, "title", "Title", true},
        {0x39, "game_over", "Game over", true},
        {0x40, "boss_1", "Stage 1's boss"},
        {0x41, "boss_3", "Stage 3's boss"},
        {0x42, "boss_4", "Stage 4's boss"},
        {0x43, "boss_5", "Stage 5's first boss"},
        {0x44, "final_boss", "Final boss"},
        {0x45, "stage_clear", "Stage clear", true},
        {0x46, "last_stage_clear", "Last stage clear"},
        {0x4B, "untitled_4b", "Untitled (over a minute)"},
        {0x50, "title_2", "Title, the board's other setting", true},
        {0x51, "untitled_51", "Untitled (18 seconds)", true},
        {0x52, "untitled_52", "Untitled (9 seconds)", true},
        {0x53, "untitled_53", "Untitled (over a minute, 53)"},
        {0x55, "ranking", "Ranking"},
        {0x5F, "untitled_5f", "Untitled (7 seconds)", true},
    };
}

} // namespace neogecomp
