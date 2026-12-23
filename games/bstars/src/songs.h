// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Baseball Stars Professional: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x26, "opening", "Opening"},
        {0x27, "untitled_27", "Untitled (loops every 5 seconds, 27)"},
        {0x28, "play_1", "The match (1)"},
        {0x29, "untitled_29", "Untitled (loops every 53 seconds, 29)"},
        {0x2A, "mode", "Choosing a mode"},
        {0x2B, "untitled_2b", "Untitled (loops every 42 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (6 seconds, 2C)", true},
        {0x2D, "untitled_2d", "Untitled (loops every 61 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 61 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (3 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (loops every 151 seconds, 30)"},
        {0x31, "ready_2", "Play ball", true},
        {0x32, "between_1", "Between innings (1)", true},
        {0x33, "ready_1", "Before play"},
        {0x34, "play_2", "The match (2)"},
        {0x35, "untitled_35", "Untitled (loops every 44 seconds, 35)"},
        {0x37, "untitled_37", "Untitled (8 seconds, 37)", true},
        {0x39, "untitled_39", "Untitled (12 seconds, 39)", true},
        {0x3A, "untitled_3a", "Untitled (loops every 16 seconds, 3A)"},
        {0x3C, "untitled_3c", "Untitled (loops every 16 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (6 seconds, 3D)", true},
        {0x3F, "untitled_3f", "Untitled (6 seconds, 3F)", true},
    };
}

} // namespace neogecomp
