// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Savage Reign: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 150 seconds, 21)"},
        {0x22, "stage_1", "The first stage"},
        {0x23, "untitled_23", "Untitled (loops every 126 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 122 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 51 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 89 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 68 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 106 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 52 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 68 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 53 seconds, 2B)"},
        {0x2C, "select", "How to play and player select"},
        {0x2D, "untitled_2d", "Untitled (loops every 35 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (12 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (10 seconds, 2F)", true},
        {0x30, "opening", "Opening"},
        {0x31, "untitled_31", "Untitled (loops every 4 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (5 seconds, 32)", true},
        {0x33, "untitled_33", "Untitled (loops every 28 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (10 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (loops every 9 seconds, 35)"},
        {0x38, "untitled_38", "Untitled (loops every 63 seconds, 38)"},
        {0x3A, "untitled_3a", "Untitled (loops every 46 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 95 seconds, 3B)"},
        {0x40, "untitled_40", "Untitled (1 seconds, 40)", true},
        {0x41, "untitled_41", "Untitled (1 seconds, 41)", true},
        {0x42, "untitled_42", "Untitled (1 seconds, 42)", true},
        {0x43, "untitled_43", "Untitled (1 seconds, 43)", true},
        {0x44, "untitled_44", "Untitled (0 seconds, 44)", true},
        {0x45, "untitled_45", "Untitled (1 seconds, 45)", true},
        {0x46, "untitled_46", "Untitled (9 seconds, 46)", true},
        {0x47, "untitled_47", "Untitled (9 seconds, 47)", true},
        {0x4A, "untitled_4a", "Untitled (2 seconds, 4A)", true},
        {0x4B, "untitled_4b", "Untitled (loops every 59 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 14 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (loops every 12 seconds, 4D)"},
        {0x4E, "untitled_4e", "Untitled (loops every 23 seconds, 4E)"},
        {0x4F, "untitled_4f", "Untitled (3 seconds, 4F)", true},
        {0x50, "untitled_50", "Untitled (3 seconds, 50)", true},
        {0x51, "untitled_51", "Untitled (33 seconds, 51)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
