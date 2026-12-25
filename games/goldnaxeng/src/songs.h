// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Golden Axe Neo Geo: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game's program asks for it. One whose place is not known is listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0xC0, "boss", "Boss, and stage 5"},
        {0xC1, "stage_1", "Stage 1"},
        {0xC2, "last_boss", "Last boss"},
        {0xC3, "stage_2", "Stage 2"},
        {0xC4, "untitled_c4", "Untitled (2 seconds, C4)", true},
        {0xC5, "select", "Player select"},
        {0xC6, "untitled_c6", "Untitled (loops every 39 seconds, C6)"},
        {0xC7, "between_stages", "Between the stages", true},
        {0xC8, "stage_3", "Stage 3"},
        {0xC9, "last_clear", "Last boss beaten", true},
        {0xCA, "untitled_ca", "Untitled (64 seconds, CA)", true},
        {0xCB, "stage_4", "Stage 4"},
        {0xCC, "ending", "Ending"},
        {0xCD, "opening", "Opening", true},
    };
}

} // namespace neogecomp
