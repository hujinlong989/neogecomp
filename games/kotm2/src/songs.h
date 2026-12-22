// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// King of the Monsters 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (over a minute, 21)"},
        {0x22, "untitled_22", "Untitled (loops every 115 seconds, 22)"},
        {0x23, "opening", "Opening"},
        {0x24, "monsters", "Opening: the monsters"},
        {0x25, "untitled_25", "Untitled (loops every 3 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (16 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (65 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (53 seconds, 28)"},
        {0x2A, "untitled_2a", "Untitled (loops every 19 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (8 seconds, 2B)", true},
        {0x2C, "untitled_2c", "Untitled (12 seconds, 2C)", true},
        {0x2D, "untitled_2d", "Untitled (11 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (8 seconds, 2E)", true},
        {0x2F, "stage_1", "Stage 1"},
        {0x30, "stage_4", "Stage 4"},
        {0x31, "untitled_31", "Untitled (loops every 47 seconds, 31)"},
        {0x32, "stage_2", "Stage 2"},
        {0x33, "untitled_33", "Untitled (loops every 81 seconds, 33)"},
        {0x34, "choose", "Choosing a game and a monster"},
        {0x35, "untitled_35", "Untitled (loops every 71 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 108 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (5 seconds, 37)", true},
        {0x38, "stage_7", "Stage 7"},
        {0x39, "untitled_39", "Untitled (4 seconds, 39)", true},
        {0x40, "untitled_40", "Untitled (loops every 47 seconds, 40)"},
        {0x41, "stage_3", "Stage 3"},
        {0x42, "coming", "The monsters set out", true},
        {0x43, "untitled_43", "Untitled (4 seconds, 43)", true},
        {0x44, "stage_5", "Stage 5"},
        {0x45, "untitled_45", "Untitled (over a minute, 45)"},
        {0x46, "stage_6", "Stage 6"},
        {0x47, "untitled_47", "Untitled (loops every 24 seconds, 47)"},
        {0x48, "untitled_48", "Untitled (11 seconds, 48)", true},
        {0x49, "untitled_49", "Untitled (loops every 19 seconds, 49)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
