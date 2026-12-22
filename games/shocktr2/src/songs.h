// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Shock Troopers: 2nd Squad: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "how_to_play", "How to play"},
        {0x22, "game_over", "Game over"},
        {0x23, "select", "Soldier select"},
        {0x24, "map", "Map", true},
        {0x25, "untitled_25", "Untitled (10 seconds, 25)", true},
        {0x27, "untitled_27", "Untitled (loops every 6 seconds, 27)"},
        {0x28, "stage_1", "Stage 1"},
        {0x29, "quarry", "Stage 2 (quarry)"},
        {0x2A, "riverside", "Stage 2 (riverside)"},
        {0x2B, "convoy", "Stage 3 (convoy)"},
        {0x2C, "street", "Stage 3 (street)"},
        {0x2D, "stage_4", "Stage 4"},
        {0x2F, "stage_5", "Stage 5"},
        {0x30, "untitled_30", "Untitled (3 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (over a minute, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 10 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 10 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (over a minute, 34)"},
        {0x35, "untitled_35", "Untitled (over a minute, 35)"},
        {0x36, "untitled_36", "Untitled (over a minute, 36)"},
        {0x38, "last_stage", "Last stage"},
        {0x39, "last_boss", "Last boss"},
        {0x3A, "continue", "Continue"},
        {0x3B, "untitled_3b", "Untitled (17 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (16 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (loops every 127 seconds, 3D)"},
        {0x3E, "rank", "Rank", true},
        {0x40, "opening", "Opening", true},
        {0x50, "untitled_50", "Untitled (28 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (20 seconds, 51)"},
        {0x5F, "untitled_5f", "Untitled (6 seconds, 5F)", true},
    };
}

} // namespace neogecomp
