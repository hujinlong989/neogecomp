// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Magician Lord: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "untitled_04", "Untitled (4 seconds, 04)", true},
        {0x05, "stage_4", "Stage 4"},
        {0x06, "lost", "A life lost", true},
        {0x07, "untitled_07", "Untitled (9 seconds, 07)", true},
        {0x08, "stage_5", "Stage 5"},
        {0x10, "stage_1", "Stages 1 and 6"},
        {0x11, "untitled_11", "Untitled (loops every 58 seconds, 11)"},
        {0x12, "stage_2", "Stages 2 and 7"},
        {0x13, "untitled_13", "Untitled (79 seconds, 13)"},
        {0x14, "opening", "Opening", true},
        {0x15, "untitled_15", "Untitled (72 seconds, 15)"},
        {0x16, "stage_8", "Stage 8"},
        {0x18, "untitled_18", "Untitled (109 seconds, 18)"},
        {0x19, "untitled_19", "Untitled (52 seconds, 19)"},
        {0x1A, "untitled_1a", "Untitled (loops every 6 seconds, 1A)"},
        {0x1B, "untitled_1b", "Untitled (loops every 59 seconds, 1B)"},
        {0x1C, "stage_3", "Stage 3"},
    };
}

} // namespace neogecomp
