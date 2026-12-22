// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Alpha Mission II: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (4 seconds, 21)", true},
        {0x22, "untitled_22", "Untitled (133 seconds, 22)"},
        {0x23, "boss_4", "Boss of area 4"},
        {0x24, "boss_1", "Boss of area 1"},
        {0x25, "boss_3", "Boss of area 3"},
        {0x26, "boss_6", "Boss of area 6"},
        {0x27, "boss_7", "Boss of area 7"},
        {0x28, "untitled_28", "Untitled (loops every 111 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 111 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 111 seconds, 2A)"},
        {0x2C, "untitled_2c", "Untitled (loops every 111 seconds, 2C)"},
        {0x2D, "area_5", "Area 5"},
        {0x2E, "area_4", "Area 4"},
        {0x2F, "untitled_2f", "Untitled (8 seconds, 2F)", true},
        {0x30, "area_1", "Area 1"},
        {0x31, "untitled_31", "Untitled (126 seconds, 31)"},
        {0x32, "area_2", "Area 2"},
        {0x33, "area_8", "Area 8"},
        {0x34, "untitled_34", "Untitled (loops every 65 seconds, 34)"},
        {0x36, "area_6", "Area 6"},
        {0x37, "area_7", "Area 7"},
        {0x38, "untitled_38", "Untitled (loops every 63 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (over a minute, 39)"},
        {0x3A, "area_3", "Area 3"},
        {0x3B, "opening", "Opening", true},
        {0x3C, "untitled_3c", "Untitled (9 seconds, 3C)", true},
        {0x3D, "untitled_3d", "Untitled (3 seconds, 3D)", true},
        {0x3E, "untitled_3e", "Untitled (loops every 4 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (2 seconds, 3F)", true},
        {0x40, "untitled_40", "Untitled (loops every 29 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (loops every 85 seconds, 41)"},
        {0x42, "untitled_42", "Untitled (loops every 66 seconds, 42)"},
        {0x50, "start", "The game starts"},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
