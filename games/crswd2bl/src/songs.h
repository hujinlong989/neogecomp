// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Crossed Swords II: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "untitled_04", "Untitled (33 seconds, 04)"},
        {0x05, "act_5", "Act 5"},
        {0x06, "untitled_06", "Untitled (35 seconds, 06)"},
        {0x07, "how_to_play", "How to play"},
        {0x08, "untitled_08", "Untitled (loops every 5 seconds, 08)"},
        {0x09, "map", "The map", true},
        {0x0A, "untitled_0a", "Untitled (loops every 4 seconds, 0A)"},
        {0x0B, "act_11", "Act 11"},
        {0x0C, "untitled_0c", "Untitled (32 seconds, 0C)"},
        {0x0D, "act_7", "Act 7"},
        {0x0E, "untitled_0e", "Untitled (loops every 169 seconds, 0E)"},
        {0x0F, "untitled_0f", "Untitled (5 seconds, 0F)", true},
        {0x10, "untitled_10", "Untitled (loops every 86 seconds, 10)"},
        {0x11, "untitled_11", "Untitled (138 seconds, 11)"},
        {0x12, "game_over", "Game over", true},
        {0x13, "untitled_13", "Untitled (30 seconds, 13)"},
        {0x14, "act_1", "Act 1"},
        {0x16, "untitled_16", "Untitled (loops every 71 seconds, 16)"},
        {0x17, "untitled_17", "Untitled (loops every 38 seconds, 17)"},
        {0x18, "untitled_18", "Untitled (over a minute, 18)"},
        {0x19, "untitled_19", "Untitled (over a minute, 19)"},
        {0x1A, "untitled_1a", "Untitled (28 seconds, 1A)"},
        {0x1B, "untitled_1b", "Untitled (loops every 2 seconds, 1B)"},
        {0x1C, "untitled_1c", "Untitled (28 seconds, 1C)"},
        {0x1D, "act_9", "Act 9"},
        {0x1E, "opening", "Opening"},
        {0x1F, "untitled_1f", "Untitled (loops every 38 seconds, 1F)"},
        {0x23, "untitled_23", "Untitled (50 seconds, 23)"},
    };
}

} // namespace neogecomp
