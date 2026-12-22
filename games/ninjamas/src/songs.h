// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Master's: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0xC0, "sasuke", "Sasuke"},
        {0xC1, "kamui", "Kamui"},
        {0xC2, "raiga", "Raiga"},
        {0xC3, "tenho", "Tenho"},
        {0xC4, "karasu", "Karasu"},
        {0xC5, "houoh", "Houoh"},
        {0xC6, "natsume", "Natsume"},
        {0xC7, "goemon", "Goemon"},
        {0xC8, "unzen", "Unzen"},
        {0xC9, "kasumi", "Kasumi"},
        {0xCA, "ranmaru", "Ranmaru"},
        {0xCB, "nobunaga", "Nobunaga"},
        {0xD0, "title", "Title"},
        {0xD1, "how_to_play", "How to play"},
        {0xD2, "select", "Player select"},
        {0xD3, "untitled_d3", "Untitled (7 seconds, D3)", true},
        {0xD4, "untitled_d4", "Untitled (2 seconds, D4)", true},
        {0xD5, "untitled_d5", "Untitled (13 seconds, D5)"},
        {0xD6, "untitled_d6", "Untitled (3 seconds, D6)", true},
        {0xD7, "untitled_d7", "Untitled (89 seconds, D7)"},
        {0xD8, "untitled_d8", "Untitled (loops every 9 seconds, D8)"},
        {0xD9, "untitled_d9", "Untitled (loops every 17 seconds, D9)"},
        {0xE0, "untitled_e0", "Untitled (loops every 3 seconds, E0)"},
        {0xE1, "untitled_e1", "Untitled (33 seconds, E1)"},
        {0xE2, "untitled_e2", "Untitled (loops every 8 seconds, E2)"},
        {0xE3, "untitled_e3", "Untitled (loops every 2 seconds, E3)"},
        {0xE4, "untitled_e4", "Untitled (loops every 3 seconds, E4)"},
        {0xE5, "untitled_e5", "Untitled (49 seconds, E5)"},
        {0xE6, "untitled_e6", "Untitled (loops every 3 seconds, E6)"},
        {0xE7, "untitled_e7", "Untitled (loops every 9 seconds, E7)"},
        {0xE8, "untitled_e8", "Untitled (loops every 3 seconds, E8)"},
        {0xE9, "untitled_e9", "Untitled (loops every 8 seconds, E9)"},
        {0xEA, "untitled_ea", "Untitled (31 seconds, EA)"},
        {0xEB, "untitled_eb", "Untitled (32 seconds, EB)"},
        {0xEE, "untitled_ee", "Untitled (loops every 72 seconds, EE)"},
    };
}

} // namespace neogecomp
