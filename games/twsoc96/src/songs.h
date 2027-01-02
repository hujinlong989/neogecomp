// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Tecmo World Soccer '96's music, by where it plays (from the game's sound commands, each piece timed on its own).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "team_select", "Play instruction and team select"},
        {0x05, "opponent", "The opponent"},
        {0x06, "goal_2", "Goal (2)"},
        {0x07, "goal_1", "Goal (1)"},
        {0x08, "untitled_08", "Untitled (3 seconds, 08)", true},
        {0x09, "full_time", "Full time"},
        {0x0A, "untitled_0a", "Untitled (loops every 25 seconds, 0A)"},
        {0x0B, "result", "Match result"},
        {0x0C, "ending", "Ending", true},
        {0x0D, "untitled_0d", "Untitled (4 seconds, 0D)", true},
        {0x0E, "untitled_0e", "Untitled (loops every 2 seconds, 0E)"},
    };
}

} // namespace neogecomp
