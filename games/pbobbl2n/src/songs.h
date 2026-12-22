// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Puzzle Bobble 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x100, "untitled_100", "Untitled (100)"},
        {0x101, "untitled_101", "Untitled (101)"},
        {0x102, "untitled_102", "Untitled (102)"},
        {0x103, "untitled_103", "Untitled (103)"},
        {0x104, "untitled_104", "Untitled (104)"},
        {0x105, "untitled_105", "Untitled (105)"},
        {0x106, "untitled_106", "Untitled (106)"},
        {0x107, "untitled_107", "Untitled (107)"},
        {0x108, "untitled_108", "Untitled (108)"},
        {0x109, "untitled_109", "Untitled (109)"},
        {0x10A, "untitled_10a", "Untitled (10A)"},
        {0x10B, "untitled_10b", "Untitled (10B)"},
        {0x10C, "untitled_10c", "Untitled (10C)"},
        {0x10D, "untitled_10d", "Untitled (10D)"},
        {0x10E, "untitled_10e", "Untitled (10E)"},
        {0x10F, "untitled_10f", "Untitled (10F)"},
        {0x110, "rounds_3", "Round 3 and the ones after it"},
        {0x111, "untitled_111", "Untitled (111)"},
        {0x112, "untitled_112", "Untitled (112)"},
        {0x113, "round_2", "Round 2"},
        {0x114, "untitled_114", "Untitled (114)"},
        {0x115, "match", "A match of two players"},
        {0x116, "round_1", "Round 1"},
        {0x117, "untitled_117", "Untitled (117)"},
        {0x118, "untitled_118", "Untitled (118)"},
        {0x119, "untitled_119", "Untitled (119)"},
        {0x11A, "game_select", "Game select"},
        {0x11B, "untitled_11b", "Untitled (11B)"},
        {0x11C, "round_starts", "A round starts", true},
        {0x11D, "continue", "Continue"},
        {0x11E, "untitled_11e", "Untitled (11E)"},
        {0x11F, "title", "Title", true},
        {0x120, "untitled_120", "Untitled (120)"},
        {0x121, "game_over", "Game over", true},
        {0x122, "untitled_122", "Untitled (122)"},
        {0x123, "round_over", "A round of a match is over", true},
        {0x124, "untitled_124", "Untitled (124)"},
        {0x125, "untitled_125", "Untitled (125)"},
        {0x126, "untitled_126", "Untitled (126)"},
        {0x127, "untitled_127", "Untitled (127)"},
        {0x128, "untitled_128", "Untitled (128)"},
        {0x129, "untitled_129", "Untitled (129)"},
        {0x12A, "untitled_12a", "Untitled (12A)"},
        {0x12B, "untitled_12b", "Untitled (12B)"},
        {0x12C, "untitled_12c", "Untitled (12C)"},
        {0x12D, "untitled_12d", "Untitled (12D)"},
        {0x12E, "untitled_12e", "Untitled (12E)"},
        {0x12F, "untitled_12f", "Untitled (12F)"},
    };
}

} // namespace neogecomp
