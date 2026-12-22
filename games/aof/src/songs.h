// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Art of Fighting: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "todoh", "Todoh"},
        {0x22, "jack", "Jack"},
        {0x23, "lee", "Lee"},
        {0x24, "king", "King"},
        {0x25, "micky", "Micky"},
        {0x26, "john", "John"},
        {0x27, "mr_big", "Mr. Big"},
        {0x28, "mr_karate", "Mr. Karate"},
        {0x29, "opening", "Opening"},
        {0x2A, "untitled_2a", "Untitled (55 seconds, 2A)"},
        {0x2B, "how_to_play", "How to play"},
        {0x2C, "untitled_2c", "Untitled (loops every 15 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 4 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 30 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (11 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (loops every 2 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 3 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 4 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 4 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 5 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 8 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 5 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 9 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (2 seconds, 38)", true},
        {0x39, "untitled_39", "Untitled (2 seconds, 39)", true},
        {0x3A, "select", "Player select", true},
        {0x3B, "untitled_3b", "Untitled (36 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (30 seconds, 3C)"},
        {0x40, "untitled_40", "Untitled (loops every 15 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (loops every 8 seconds, 41)"},
        {0x42, "untitled_42", "Untitled (2 seconds, 42)", true},
        {0x43, "untitled_43", "Untitled (1 seconds, 43)", true},
        {0x44, "untitled_44", "Untitled (3 seconds, 44)", true},
        {0x45, "untitled_45", "Untitled (2 seconds, 45)", true},
        {0x46, "story", "Before the first fight"},
        {0x47, "untitled_47", "Untitled (loops every 6 seconds, 47)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
