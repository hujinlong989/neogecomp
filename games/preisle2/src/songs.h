// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Prehistoric Isle 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "stage_2", "Stage 2"},
        {0x22, "stage_1", "Stage 1"},
        {0x23, "boss", "Boss"},
        {0x24, "stage_5", "Stage 5"},
        {0x25, "stage_4", "Stage 4"},
        {0x26, "continue", "Continue"},
        {0x27, "game_over", "Game over", true},
        {0x28, "untitled_28", "Untitled (loops every 3 seconds, 28)"},
        {0x29, "stage_3", "Stage 3"},
        {0x2A, "untitled_2a", "Untitled (loops every 10 seconds, 2A)"},
        {0x2B, "title", "Title"},
        {0x2C, "how_to_play", "How to play"},
        {0x2D, "select", "Player select"},
        {0x2E, "untitled_2e", "Untitled (loops every 56 seconds, 2E)"},
        {0x2F, "stage_6", "Stage 6"},
        {0x30, "clear", "Stage clear", true},
        {0x31, "untitled_31", "Untitled (loops every 114 seconds, 31)"},
        {0x32, "ending", "Ending"},
        {0x33, "untitled_33", "Untitled (loops every 7 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 7 seconds, 34)"},
    };
}

} // namespace neogecomp
