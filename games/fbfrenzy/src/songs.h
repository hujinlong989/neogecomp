// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Football Frenzy: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "play", "The game"},
        {0x22, "untitled_22", "Untitled (loops every 43 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 33 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 29 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (16 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 8 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 5 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 10 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (9 seconds, 29)", true},
        {0x2B, "untitled_2b", "Untitled (3 seconds, 2B)", true},
        {0x2C, "untitled_2c", "Untitled (9 seconds, 2C)", true},
        {0x2D, "untitled_2d", "Untitled (37 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (5 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (2 seconds, 2F)", true},
        {0x30, "title", "Title", true},
        {0x31, "mode_select", "Play mode select"},
        {0x32, "untitled_32", "Untitled (loops every 7 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (18 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (10 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (10 seconds, 35)", true},
        {0x36, "untitled_36", "Untitled (6 seconds, 36)", true},
        {0x37, "untitled_37", "Untitled (43 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (3 seconds, 38)", true},
        {0x3B, "untitled_3b", "Untitled (4 seconds, 3B)", true},
        {0x3D, "untitled_3d", "Untitled (5 seconds, 3D)", true},
        {0x3E, "untitled_3e", "Untitled (loops every 22 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (4 seconds, 3F)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
