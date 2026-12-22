// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Puzzle Bobble: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 45 seconds, 21)"},
        {0x22, "lost", "Round lost", true},
        {0x23, "untitled_23", "Untitled (15 seconds, 23)"},
        {0x24, "versus", "1P against 2P"},
        {0x25, "rounds", "The rounds"},
        {0x26, "danger", "The bubbles near the line"},
        {0x27, "untitled_27", "Untitled (65 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (56 seconds, 28)"},
        {0x29, "title", "Title", true},
        {0x30, "untitled_30", "Untitled (11 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (loops every 30 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (16 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (14 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 3 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 30 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 16 seconds, 36)"},
    };
}

} // namespace neogecomp
