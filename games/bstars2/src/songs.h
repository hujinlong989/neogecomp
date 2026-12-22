// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Baseball Stars 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 76 seconds, 21)"},
        {0x22, "untitled_22", "Untitled (loops every 8 seconds, 22)"},
        {0x23, "game_3", "Game (3)"},
        {0x24, "select", "Team select"},
        {0x25, "game_1", "Game (1)"},
        {0x26, "game_2", "Game (2)"},
        {0x27, "versus", "The two teams", true},
        {0x28, "untitled_28", "Untitled (loops every 14 seconds, 28)"},
        {0x29, "title", "Title", true},
        {0x2A, "sides", "Change of sides"},
        {0x2B, "untitled_2b", "Untitled (8 seconds, 2B)", true},
        {0x2C, "untitled_2c", "Untitled (8 seconds, 2C)", true},
        {0x2D, "untitled_2d", "Untitled (31 seconds, 2D)"},
        {0x2E, "start", "Start", true},
        {0x30, "untitled_30", "Untitled (loops every 15 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (1 seconds, 31)", true},
        {0x40, "untitled_40", "Untitled (12 seconds, 40)", true},
        {0x41, "untitled_41", "Untitled (11 seconds, 41)", true},
        {0x42, "untitled_42", "Untitled (10 seconds, 42)", true},
        {0x43, "out", "Out", true},
        {0x44, "untitled_44", "Untitled (38 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (5 seconds, 45)", true},
    };
}

} // namespace neogecomp
