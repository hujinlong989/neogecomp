// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Stakes Winner: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "race", "The race"},
        {0x22, "untitled_22", "Untitled (loops every 40 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 23 seconds, 23)"},
        {0x24, "last_corner", "The last corner"},
        {0x25, "fanfare", "Fanfare", true},
        {0x26, "big_fanfare", "Fanfare, the later races", true},
        {0x27, "untitled_27", "Untitled (11 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (11 seconds, 28)", true},
        {0x29, "untitled_29", "Untitled (12 seconds, 29)", true},
        {0x2A, "untitled_2a", "Untitled (8 seconds, 2A)", true},
        {0x2B, "how_to_play", "How to play"},
        {0x2C, "result", "Result"},
        {0x2D, "finish_order", "Order of finish"},
        {0x2E, "untitled_2e", "Untitled (loops every 34 seconds, 2E)"},
        {0x2F, "ranking", "The horses' times"},
        {0x30, "untitled_30", "Untitled (loops every 55 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 22 seconds, 31)"},
        {0x32, "name", "Name entry"},
        {0x33, "untitled_33", "Untitled (17 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (22 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 118 seconds, 35)"},
        {0x36, "title", "Title"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
