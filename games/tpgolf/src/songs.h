// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Top Player's Golf: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (5 seconds, 21)", true},
        {0x22, "untitled_22", "Untitled (4 seconds, 22)", true},
        {0x23, "untitled_23", "Untitled (4 seconds, 23)", true},
        {0x24, "untitled_24", "Untitled (4 seconds, 24)", true},
        {0x25, "golfers", "Choosing a golfer"},
        {0x26, "untitled_26", "Untitled (loops every 77 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 19 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 39 seconds, 28)"},
        {0x29, "hole_1", "Hole 1"},
        {0x2B, "hole_2", "Hole 2"},
        {0x2C, "untitled_2c", "Untitled (loops every 57 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (4 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (3 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (5 seconds, 2F)", true},
        {0x30, "stroke_limit", "Too many strokes", true},
        {0x31, "untitled_31", "Untitled (2 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (6 seconds, 32)", true},
        {0x33, "continue", "Continue", true},
        {0x34, "untitled_34", "Untitled (5 seconds, 34)", true},
        {0x35, "opening", "Opening", true},
        {0x37, "untitled_37", "Untitled (20 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (20 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (4 seconds, 39)", true},
        {0x3A, "untitled_3a", "Untitled (2 seconds, 3A)", true},
        {0x3B, "caddie", "Choosing a mode, and the caddie's advice"},
    };
}

} // namespace neogecomp
