// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Art of Fighting 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (4 seconds, 20)", true},
        {0x21, "mr_big", "Mr. Big"},
        {0x22, "lee", "Lee"},
        {0x23, "takuma", "Takuma"},
        {0x24, "john", "John"},
        {0x25, "eiji", "Eiji"},
        {0x26, "ryo", "Ryo"},
        {0x27, "yuri", "Yuri"},
        {0x28, "robert", "Robert"},
        {0x29, "opening", "Opening"},
        {0x2A, "untitled_2a", "Untitled (168 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 10 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 10 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (7 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (9 seconds, 2E)", true},
        {0x2F, "game_over", "Game over", true},
        {0x30, "jack", "Jack"},
        {0x31, "king", "King"},
        {0x32, "untitled_32", "Untitled (loops every 60 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (7 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (loops every 15 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 15 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 33 seconds, 36)"},
        {0x40, "untitled_40", "Untitled (loops every 4 seconds, 40)"},
        {0x41, "select", "Player select"},
        {0x42, "continue", "Continue"},
        {0x43, "untitled_43", "Untitled (loops every 8 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (loops every 8 seconds, 44)"},
        {0x45, "robert_before", "Before Robert's fight"},
        {0x46, "micky_before", "Before Micky's fight"},
        {0x47, "untitled_47", "Untitled (loops every 10 seconds, 47)"},
        {0x48, "untitled_48", "Untitled (loops every 12 seconds, 48)"},
        {0x49, "untitled_49", "Untitled (loops every 18 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (loops every 7 seconds, 4A)"},
        {0x4B, "untitled_4b", "Untitled (loops every 18 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 9 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (loops every 17 seconds, 4D)"},
        {0x4E, "untitled_4e", "Untitled (loops every 4 seconds, 4E)"},
        {0x50, "micky", "Micky"},
        {0x51, "temjin", "Temjin"},
        {0x52, "geese", "Geese"},
        {0x5F, "untitled_5f", "Untitled (12 seconds, 5F)", true},
    };
}

} // namespace neogecomp
