// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pleasure Goal: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x22, "untitled_22", "Untitled (loops every 88 seconds, 22)"},
        {0x23, "match", "Match"},
        {0x24, "untitled_24", "Untitled (loops every 69 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 83 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 97 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 66 seconds, 27)"},
        {0x28, "goal", "Goal", true},
        {0x29, "untitled_29", "Untitled (6 seconds, 29)", true},
        {0x2A, "how_to_play", "How to play"},
        {0x2B, "mode_select", "Mode select"},
        {0x2C, "untitled_2c", "Untitled (loops every 7 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (5 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (loops every 47 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 8 seconds, 2F)"},
        {0x30, "game_1", "The game presented"},
        {0x31, "untitled_31", "Untitled (loops every 46 seconds, 31)"},
        {0x32, "opening", "Opening"},
        {0x33, "untitled_33", "Untitled (loops every 19 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 71 seconds, 34)"},
        {0x52, "untitled_52", "Untitled (loops every 88 seconds, 52)"},
        {0x53, "teams_enter", "Before the kick-off"},
        {0x54, "untitled_54", "Untitled (loops every 69 seconds, 54)"},
        {0x55, "untitled_55", "Untitled (loops every 83 seconds, 55)"},
        {0x56, "untitled_56", "Untitled (loops every 97 seconds, 56)"},
        {0x57, "untitled_57", "Untitled (loops every 66 seconds, 57)"},
        {0x58, "untitled_58", "Untitled (loops every 71 seconds, 58)"},
        {0x5D, "logo", "The maker's logo", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
