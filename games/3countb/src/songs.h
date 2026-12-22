// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// 3 Count Bout: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 46 seconds, 21)"},
        {0x22, "first_ring", "First ring, T. Rogers"},
        {0x23, "untitled_23", "Untitled (loops every 49 seconds, 23)"},
        {0x24, "mode_select", "Mode select"},
        {0x25, "untitled_25", "Untitled (loops every 18 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 6 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 173 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (99 seconds, 28)"},
        {0x29, "game_over", "Game over", true},
        {0x2A, "continue", "Continue"},
        {0x2B, "grab_him", "Grab him"},
        {0x2C, "untitled_2c", "Untitled (loops every 14 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 13 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 30 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 34 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 9 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 11 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 44 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 43 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (3 seconds, 34)", true},
        {0x35, "selected", "Selected"},
        {0x36, "untitled_36", "Untitled (loops every 26 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 7 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (loops every 8 seconds, 38)"},
        {0x39, "opening", "Opening", true},
        {0x40, "untitled_40", "Untitled (loops every 44 seconds, 40)"},
        {0x41, "demonstration", "Demonstration"},
        {0x42, "untitled_42", "Untitled (7 seconds, 42)", true},
    };
}

} // namespace neogecomp
