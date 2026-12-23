// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// World Heroes 2 Jet: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is named for
// where the game asks for it (its table of stages' songs, 014DDC, and playing it with the sound commands logged). One whose
// place is not known is listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "castle_gate", "The castle gate"},
        {0x06, "most_stages", "Most stages"},
        {0x0A, "castle_thunder", "The castle in a thunderstorm"},
        {0x0B, "temple", "The temple at night"},
        {0x0C, "fountain", "The fountain"},
        {0x0D, "castle_gate_2", "The castle gate, second"},
        {0x0E, "untitled_0e", "Untitled (22 seconds, 0E)"},
        {0x0F, "untitled_0f", "Untitled (loops every 22 seconds)"},
        {0x10, "germany", "Germany"},
        {0x11, "untitled_11", "Untitled (28 seconds, 11)"},
        {0x12, "untitled_12", "Untitled (15 seconds, 12)"},
        {0x13, "untitled_13", "Untitled (27 seconds, 13)"},
        {0x14, "untitled_14", "Untitled (4 seconds, 14)", true},
        {0x15, "versus", "Versus", true},
        {0x16, "untitled_16", "Untitled (5 seconds, 16)", true},
        {0x17, "carnival", "The carnival"},
        {0x18, "usa", "USA"},
        {0x19, "opening", "Opening", true},
        {0x1A, "gong", "The gong"},
        {0x1B, "untitled_1b", "Untitled (21 seconds, 1B)"},
        {0x1C, "untitled_1c", "Untitled (over a minute, 1C)"},
        {0x1D, "untitled_1d", "Untitled (27 seconds, 1D)"},
        {0x1E, "untitled_1e", "Untitled (loops, 1E)"},
        {0x1F, "untitled_1f", "Untitled (23 seconds, 1F)"},
        {0x2E, "untitled_2e", "Untitled (5 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (12 seconds, 2F)", true},
        {0x30, "bull", "Bull bonus stage"},
        {0x31, "player_select", "Player select"},
        {0x32, "untitled_32", "Untitled (18 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (7 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (6 seconds, 34)", true},
        {0x35, "game_over", "Game over", true},
        {0x36, "untitled_36", "Untitled (7 seconds, 36)", true},
        {0x37, "untitled_37", "Untitled (21 seconds, 37)"},
        {0x39, "untitled_39", "Untitled (over a minute, 39)"},
        {0x40, "untitled_40", "Untitled (over a minute, 40)"},
        {0x42, "untitled_42", "Untitled (loops, 42)"},
    };
}

} // namespace neogecomp
