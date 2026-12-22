// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Top Hunter: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "continue", "Continue", true},
        {0x22, "how_to_play", "How to play"},
        {0x23, "world_select", "World select"},
        {0x24, "forest", "Forest"},
        {0x25, "untitled_25", "Untitled (loops every 68 seconds, 25)"},
        {0x28, "untitled_28", "Untitled (loops every 32 seconds, 28)"},
        {0x2A, "untitled_2a", "Untitled (loops every 27 seconds, 2A)"},
        {0x2C, "forest_boss_3", "Forest 3's boss"},
        {0x2D, "wind", "Wind 1 and 3"},
        {0x2E, "untitled_2e", "Untitled (loops every 10 seconds, 2E)"},
        {0x2F, "wind_2", "Wind 2"},
        {0x30, "wind_boss_3", "Wind 3's boss"},
        {0x31, "fire", "Fire 1 and 2"},
        {0x32, "untitled_32", "Untitled (loops every 32 seconds, 32)"},
        {0x33, "fire_3", "Fire 3"},
        {0x34, "fire_boss_3", "Fire 3's boss"},
        {0x35, "ice_1", "Ice 1"},
        {0x36, "ice_2", "Ice 2"},
        {0x37, "ice_3", "Ice 3"},
        {0x38, "ice_boss_3", "Ice 3's boss"},
        {0x39, "last_stage", "The last stage"},
        {0x3A, "untitled_3a", "Untitled (11 seconds, 3A)", true},
        {0x3B, "klapton", "Captain Klapton", true},
        {0x3C, "untitled_3c", "Untitled (over a minute, 3C)"},
        {0x3D, "untitled_3d", "Untitled (over a minute, 3D)"},
        {0x3E, "untitled_3e", "Untitled (3 seconds, 3E)", true},
        {0x3F, "untitled_3f", "Untitled (2 seconds, 3F)", true},
        {0x40, "untitled_40", "Untitled (4 seconds, 40)", true},
        {0x41, "untitled_41", "Untitled (4 seconds, 41)", true},
        {0x42, "untitled_42", "Untitled (loops every 6 seconds, 42)"},
        {0x43, "untitled_43", "Untitled (loops every 21 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (8 seconds, 44)", true},
        {0x45, "untitled_45", "Untitled (92 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 78 seconds, 46)"},
        {0x49, "untitled_49", "Untitled (loops every 74 seconds, 49)"},
        {0x4A, "forest_boss", "Forest's captain"},
        {0x4B, "wind_boss", "Wind's captain"},
        {0x4C, "fire_boss", "Fire's captain"},
        {0x4D, "ice_boss", "Ice's captain"},
        {0x50, "untitled_50", "Untitled (2 seconds, 50)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
