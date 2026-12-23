// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Puzzle De Pon!: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "title", "Title"},
        {0x22, "select", "Game select"},
        {0x23, "levels_1", "Levels 1, 4, 7 and so on"},
        {0x24, "levels_2", "Levels 2, 5, 8 and so on"},
        {0x25, "levels_3", "Levels 3, 6, 9 and so on"},
        {0x26, "untitled_26", "Untitled (loops every 28 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 30 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 3 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (4 seconds, 29)", true},
        {0x2A, "untitled_2a", "Untitled (loops every 35 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 7 seconds, 2B)"},
        {0x2C, "logo", "Opening logo", true},
        {0x2D, "untitled_2d", "Untitled (2 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (6 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (3 seconds, 2F)", true},
    };
}

} // namespace neogecomp
