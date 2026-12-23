// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo-Geo Cup '98: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (17 seconds, 21)"},
        {0x22, "how_to_play", "How to play"},
        {0x23, "untitled_23", "Untitled (7 seconds, 23)", true},
        {0x24, "continue", "Continue"},
        {0x25, "untitled_25", "Untitled (loops every 8 seconds, 25)"},
        {0x26, "teams_enter", "The teams come on"},
        {0x27, "untitled_27", "Untitled (over a minute, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 78 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 23 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 56 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 12 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 8 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 8 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 8 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 8 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 7 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 7 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 68 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (12 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (12 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (9 seconds, 35)", true},
        {0x36, "final_whistle", "Final whistle", true},
        {0x37, "untitled_37", "Untitled (7 seconds, 37)", true},
        {0x38, "untitled_38", "Untitled (7 seconds, 38)", true},
        {0x39, "untitled_39", "Untitled (7 seconds, 39)", true},
        {0x3A, "untitled_3a", "Untitled (8 seconds, 3A)", true},
        {0x3C, "untitled_3c", "Untitled (over a minute, 3C)"},
        {0x3D, "title", "Title"},
        {0x3E, "untitled_3e", "Untitled (9 seconds, 3E)", true},
        {0x3F, "untitled_3f", "Untitled (9 seconds, 3F)", true},
        {0x40, "untitled_40", "Untitled (9 seconds, 40)", true},
        {0x41, "untitled_41", "Untitled (9 seconds, 41)", true},
        {0x42, "untitled_42", "Untitled (7 seconds, 42)", true},
        {0x43, "goal", "Goal", true},
        {0x44, "untitled_44", "Untitled (7 seconds, 44)", true},
        {0x45, "untitled_45", "Untitled (7 seconds, 45)", true},
        {0x46, "untitled_46", "Untitled (7 seconds, 46)", true},
        {0x47, "untitled_47", "Untitled (7 seconds, 47)", true},
        {0x48, "untitled_48", "Untitled (7 seconds, 48)", true},
        {0x49, "untitled_49", "Untitled (21 seconds, 49)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
