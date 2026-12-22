// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Over Top: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "race_1", "Race (first tune)"},
        {0x05, "race_2", "Race (second tune)"},
        {0x06, "untitled_06", "Untitled (loops every 74 seconds, 06)"},
        {0x07, "untitled_07", "Untitled (loops every 28 seconds, 07)"},
        {0x09, "untitled_09", "Untitled (5 seconds, 09)", true},
        {0x0A, "untitled_0a", "Untitled (loops every 3 seconds, 0A)"},
        {0x0B, "untitled_0b", "Untitled (loops every 87 seconds, 0B)"},
        {0x0C, "untitled_0c", "Untitled (106 seconds, 0C)"},
        {0x0D, "game_over", "Game over", true},
        {0x10, "untitled_10", "Untitled (loops every 160 seconds, 10)"},
        {0x11, "untitled_11", "Untitled (loops every 46 seconds, 11)"},
        {0x20, "untitled_20", "Untitled (loops every 91 seconds, 20)"},
        {0x30, "how_to_play", "How to play, choosing a car"},
        {0x31, "untitled_31", "Untitled (5 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (9 seconds, 32)", true},
        {0x33, "logo", "Logo", true},
        {0x34, "demo", "Demo"},
    };
}

} // namespace neogecomp
