// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Double Dragon: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0xDD, "untitled_dd", "Untitled (over a minute, DD)"},
        {0xDE, "untitled_de", "Untitled (over a minute, DE)"},
        {0xDF, "untitled_df", "Untitled (loops every 141 seconds, DF)"},
        {0xE0, "untitled_e0", "Untitled (loops every 157 seconds, E0)"},
        {0xE1, "untitled_e1", "Untitled (loops every 75 seconds, E1)"},
        {0xE2, "opening", "Opening"},
        {0xE3, "untitled_e3", "Untitled (loops every 49 seconds, E3)"},
        {0xE4, "untitled_e4", "Untitled (loops every 70 seconds, E4)"},
        {0xE5, "untitled_e5", "Untitled (5 seconds, E5)", true},
        {0xE6, "select", "Player select"},
        {0xE7, "untitled_e7", "Untitled (27 seconds, E7)"},
        {0xE8, "how_to_play", "How to play"},
        {0xE9, "stage_1", "The first stage"},
        {0xEA, "untitled_ea", "Untitled (loops every 48 seconds, EA)"},
        {0xEB, "untitled_eb", "Untitled (loops every 19 seconds, EB)"},
        {0xEC, "untitled_ec", "Untitled (loops every 25 seconds, EC)"},
        {0xED, "untitled_ed", "Untitled (loops every 45 seconds, ED)"},
    };
}

} // namespace neogecomp
