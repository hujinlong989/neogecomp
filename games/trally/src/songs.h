// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Thrash Rally: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "round_1", "Round 1, Monte Carlo"},
        {0x06, "untitled_06", "Untitled (loops every 132 seconds, 06)"},
        {0x07, "round_2", "Round 2, Safari"},
        {0x08, "mode_select", "Mode select"},
        {0x09, "untitled_09", "Untitled (loops every 7 seconds, 09)"},
        {0x0A, "untitled_0a", "Untitled (7 seconds, 0A)", true},
        {0x0B, "continue", "Continue"},
        {0x0C, "untitled_0c", "Untitled (loops every 190 seconds, 0C)"},
        {0x0D, "round_presented", "The round presented", true},
        {0x0E, "untitled_0e", "Untitled (165 seconds, 0E)"},
        {0x0F, "opening", "Opening"},
        {0x10, "round_3", "Round 3"},
        {0x11, "round_4", "Round 4"},
        {0x13, "untitled_13", "Untitled (3 seconds, 13)", true},
        {0x14, "untitled_14", "Untitled (loops every 21 seconds, 14)"},
        {0x18, "untitled_18", "Untitled (2 seconds, 18)", true},
        {0x19, "countdown", "At the start line"},
        {0x1A, "untitled_1a", "Untitled (1 seconds, 1A)", true},
        {0x1F, "untitled_1f", "Untitled (2 seconds, 1F)", true},
        {0x20, "untitled_20", "Untitled (0 seconds, 20)", true},
        {0x21, "untitled_21", "Untitled (0 seconds, 21)", true},
        {0x22, "untitled_22", "Untitled (2 seconds, 22)", true},
        {0x23, "untitled_23", "Untitled (1 seconds, 23)", true},
    };
}

} // namespace neogecomp
