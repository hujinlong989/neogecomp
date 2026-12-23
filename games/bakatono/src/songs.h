// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Bakatonosama Mahjong Manyuuki: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x30, "opening", "Opening"},
        {0x31, "castle_town", "The castle town"},
        {0x32, "untitled_32", "Untitled (loops every 92 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 4 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 32 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 4 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 28 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 36 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (loops every 29 seconds, 38)"},
        {0x39, "story", "The story"},
        {0x3A, "untitled_3a", "Untitled (loops every 10 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 10 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (loops every 10 seconds, 3C)"},
        {0x40, "hand", "A hand"},
        {0x41, "untitled_41", "Untitled (loops every 35 seconds, 41)"},
        {0x42, "untitled_42", "Untitled (loops every 124 seconds, 42)"},
        {0x44, "untitled_44", "Untitled (5 seconds, 44)", true},
        {0x45, "opponent", "The opponent presented", true},
        {0x46, "town_sign", "The town's name", true},
        {0x47, "untitled_47", "Untitled (6 seconds, 47)", true},
        {0x50, "untitled_50", "Untitled (loops every 28 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (loops every 25 seconds, 51)"},
        {0x53, "untitled_53", "Untitled (4 seconds, 53)", true},
        {0x54, "riichi", "Riichi"},
        {0x56, "untitled_56", "Untitled (3 seconds, 56)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
