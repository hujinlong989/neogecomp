// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Mutation Nation: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (26 seconds, 21)"},
        {0x22, "title", "Title", true},
        {0x23, "untitled_23", "Untitled (4 seconds, 23)", true},
        {0x24, "choice", "The choice of a player"},
        {0x25, "area_1", "Area 1"},
        {0x26, "area_3", "Area 3"},
        {0x27, "area_2", "Area 2"},
        {0x28, "area_4", "Area 4"},
        {0x29, "area_5", "Area 5"},
        {0x2A, "untitled_2a", "Untitled (loops every 20 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 30 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 60 seconds, 2C)"},
        {0x2D, "area_6", "Area 6"},
        {0x2E, "untitled_2e", "Untitled (loops every 48 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (2 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (9 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (loops every 42 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (4 seconds, 32)", true},
        {0x55, "untitled_55", "Untitled (31 seconds, 55)"},
        {0x56, "untitled_56", "Untitled (4 seconds, 56)", true},
        {0x57, "untitled_57", "Untitled (3 seconds, 57)", true},
        {0x5C, "untitled_5c", "Untitled (11 seconds, 5C)", true},
        {0x5D, "untitled_5d", "Untitled (5 seconds, 5D)", true},
        {0x5E, "untitled_5e", "Untitled (2 seconds, 5E)", true},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
