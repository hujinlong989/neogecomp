// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Spin Master: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x22, "madrid", "Stage 1"},
        {0x23, "untitled_23", "Untitled (loops every 5 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (4 seconds, 24)", true},
        {0x25, "great_wall", "Stage 5"},
        {0x26, "opening", "Opening, and stage 6"},
        {0x27, "desert", "Stages 2 and 4"},
        {0x28, "untitled_28", "Untitled (loops every 2 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (2 seconds, 29)", true},
        {0x2A, "map", "Where to next", true},
        {0x2B, "ruins", "Stages 10 and 11"},
        {0x2C, "last", "Stage 12"},
        {0x2D, "untitled_2d", "Untitled (loops every 6 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 2 seconds, 2E)"},
        {0x2F, "start", "The game begins", true},
        {0x30, "jungle", "Stages 7 and 8"},
        {0x40, "mine_cart", "Stage 3"},
        {0x41, "cave", "Stage 9"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
