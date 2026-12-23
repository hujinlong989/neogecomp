// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Jockey Grand Prix: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0xC4, "race_start", "The race, the start", true},
        {0xC5, "race_corner", "The race, the corner", true},
        {0xC6, "untitled_c6", "Untitled (5 seconds, C6)", true},
        {0xC7, "untitled_c7", "Untitled (loops every 8 seconds, C7)"},
        {0xC8, "race_straight", "The race, the straight"},
        {0xC9, "race_finish", "The race, the finish", true},
        {0xCA, "result", "Result", true},
        {0xCB, "untitled_cb", "Untitled (5 seconds, CB)", true},
        {0xCC, "gate", "The gate opens", true},
        {0xCD, "untitled_cd", "Untitled (5 seconds, CD)", true},
        {0xCE, "untitled_ce", "Untitled (5 seconds, CE)", true},
        {0xCF, "untitled_cf", "Untitled (3 seconds, CF)", true},
        {0xD0, "untitled_d0", "Untitled (3 seconds, D0)", true},
        {0xD1, "untitled_d1", "Untitled (1 seconds, D1)", true},
        {0xD3, "untitled_d3", "Untitled (1 seconds, D3)", true},
        {0xD4, "untitled_d4", "Untitled (1 seconds, D4)", true},
        {0xD5, "untitled_d5", "Untitled (1 seconds, D5)", true},
        {0xD6, "betting", "Betting"},
    };
}

} // namespace neogecomp
