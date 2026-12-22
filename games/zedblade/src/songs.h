// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Zed Blade: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "title", "Title"},
        {0x22, "select", "Player select"},
        {0x23, "stage_1", "Stage 1"},
        {0x24, "stage_2", "Stage 2"},
        {0x25, "stage_3", "Stage 3"},
        {0x26, "stage_4", "Stage 4"},
        {0x27, "stage_5", "Stage 5"},
        {0x28, "stage_6", "Stage 6"},
        {0x29, "stage_7", "Stage 7"},
        {0x2A, "boss", "Boss"},
        {0x2B, "stage_8", "Stage 8"},
        {0x2D, "ending", "Ending"},
        {0x2E, "untitled_2e", "Untitled (5 seconds, 2E)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
