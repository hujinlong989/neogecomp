// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Bomberman: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x22, "untitled_22", "Untitled (loops every 15 seconds, 22)"},
        {0x23, "demo", "Demo"},
        {0x24, "boss_4", "Boss of world 4, before it", true},
        {0x25, "world_1", "World 1"},
        {0x26, "world_2", "World 2"},
        {0x27, "world_3", "World 3"},
        {0x28, "world_4", "World 4"},
        {0x29, "world_5", "World 5"},
        {0x2A, "boss", "Boss"},
        {0x2B, "boss_3", "Boss of world 3"},
        {0x2C, "boss_5", "Last boss"},
        {0x2D, "untitled_2d", "Untitled (loops every 41 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 19 seconds, 2E)"},
        {0x2F, "how_to_play", "How to play"},
        {0x30, "untitled_30", "Untitled (loops every 11 seconds, 30)"},
        {0x31, "mode", "Choosing a mode"},
        {0x32, "untitled_32", "Untitled (loops every 4 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 18 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (4 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (loops every 8 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 8 seconds, 36)"},
        {0x37, "story", "The story begins", true},
        {0x38, "untitled_38", "Untitled (loops every 19 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 48 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 5 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 7 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (loops every 14 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (loops every 18 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (4 seconds, 3E)", true},
        {0x3F, "untitled_3f", "Untitled (5 seconds, 3F)", true},
        {0x40, "untitled_40", "Untitled (6 seconds, 40)", true},
        {0x41, "untitled_41", "Untitled (4 seconds, 41)", true},
        {0x42, "untitled_42", "Untitled (12 seconds, 42)", true},
        {0x43, "logo", "Hudson logo and opening"},
        {0x44, "untitled_44", "Untitled (loops every 8 seconds, 44)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
