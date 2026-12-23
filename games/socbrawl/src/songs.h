// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Soccer Brawl: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x25, "untitled_25", "Untitled (loops every 15 seconds, 25)"},
        {0x27, "match", "Match"},
        {0x28, "untitled_28", "Untitled (loops every 53 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 50 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 59 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 37 seconds, 2B)"},
        {0x2C, "mode_select", "Mode select"},
        {0x2D, "untitled_2d", "Untitled (loops every 19 seconds, 2D)"},
        {0x2E, "how_to_play", "How to play"},
        {0x2F, "opening", "Opening"},
        {0x30, "untitled_30", "Untitled (33 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (3 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (loops every 11 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (40 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (9 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (12 seconds, 35)", true},
        {0x36, "untitled_36", "Untitled (5 seconds, 36)", true},
        {0x37, "untitled_37", "Untitled (6 seconds, 37)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
