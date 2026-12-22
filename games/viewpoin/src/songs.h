// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Viewpoint: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is named for where
// the game asks for it (its table of stages' songs, 020056, and playing it with the sound commands logged). One whose place
// is not known is listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "sammy", "The Sammy logo", true},
        {0x22, "title", "Title"},
        {0x23, "stage_1", "Stage 1"},
        {0x24, "stage_2", "Stage 2"},
        {0x25, "stage_3", "Stage 3"},
        {0x26, "stage_4", "Stage 4"},
        {0x27, "stage_5", "Stage 5"},
        {0x28, "stage_6", "Stage 6"},
        {0x29, "boss_1", "Stage 1's boss"},
        {0x2A, "boss_2", "Stage 2's boss"},
        {0x2B, "boss_3", "Stage 3's boss"},
        {0x2C, "boss_4", "Stage 4's boss"},
        {0x2D, "untitled_2d", "Untitled (over a minute)"},
        {0x2E, "boss_6", "Stage 6's boss"},
        {0x2F, "untitled_2f", "Untitled (47 seconds)"},
        {0x32, "continue", "Continue"},
        {0x33, "ending", "Ending"},
        {0x34, "untitled_34", "Untitled (over a minute, 34)"},
        {0x35, "untitled_35", "Untitled (over a minute, 35)"},
        {0x36, "how_to_play", "How to play"},
        {0x5F, "untitled_5f", "Untitled (7 seconds)", true},
    };
}

} // namespace neogecomp
