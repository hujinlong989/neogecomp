// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Commando: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "opening", "Opening"},
        {0x05, "untitled_05", "Untitled (loops every 28 seconds, 05)"},
        {0x06, "select", "Player select"},
        {0x07, "stage_4", "Stage 4"},
        {0x08, "stage_2", "Stage 2"},
        {0x0A, "untitled_0a", "Untitled (loops every 5 seconds, 0A)"},
        {0x0B, "story", "Story"},
        {0x0C, "untitled_0c", "Untitled (loops every 39 seconds, 0C)"},
        {0x0D, "stage_7", "Stage 7"},
        {0x0E, "untitled_0e", "Untitled (9 seconds, 0E)", true},
        {0x0F, "untitled_0f", "Untitled (4 seconds, 0F)", true},
        {0x10, "untitled_10", "Untitled (over a minute, 10)"},
        {0x11, "stage_5", "Stage 5"},
        {0x12, "stage_3", "Stage 3"},
        {0x13, "untitled_13", "Untitled (loops every 4 seconds, 13)"},
        {0x14, "untitled_14", "Untitled (loops every 69 seconds, 14)"},
        {0x15, "stage_1", "Stage 1"},
        {0x16, "untitled_16", "Untitled (over a minute, 16)"},
        {0x18, "untitled_18", "Untitled (loops every 52 seconds, 18)"},
        {0x19, "untitled_19", "Untitled (4 seconds, 19)", true},
        {0x1A, "untitled_1a", "Untitled (8 seconds, 1A)", true},
        {0x1B, "stage_6", "Stage 6"},
        {0x1C, "untitled_1c", "Untitled (over a minute, 1C)"},
        {0x1D, "untitled_1d", "Untitled (loops every 40 seconds, 1D)"},
        {0x1E, "untitled_1e", "Untitled (59 seconds, 1E)"},
        {0x1F, "untitled_1f", "Untitled (loops every 44 seconds, 1F)"},
        {0x20, "briefing", "Stage introduction"},
        {0x21, "untitled_21", "Untitled (loops every 33 seconds, 21)"},
        {0x22, "untitled_22", "Untitled (loops every 11 seconds, 22)"},
        {0x24, "untitled_24", "Untitled (0 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (1 seconds, 25)", true},
        {0x26, "untitled_26", "Untitled (1 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (1 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (0 seconds, 28)", true},
        {0x29, "untitled_29", "Untitled (0 seconds, 29)", true},
        {0x2A, "untitled_2a", "Untitled (1 seconds, 2A)", true},
        {0x2B, "untitled_2b", "Untitled (1 seconds, 2B)", true},
        {0x2C, "untitled_2c", "Untitled (2 seconds, 2C)", true},
        {0x2D, "untitled_2d", "Untitled (1 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (1 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (1 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (2 seconds, 30)", true},
        {0x32, "untitled_32", "Untitled (1 seconds, 32)", true},
        {0x33, "untitled_33", "Untitled (0 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (0 seconds, 34)", true},
        {0x36, "untitled_36", "Untitled (0 seconds, 36)", true},
        {0x37, "untitled_37", "Untitled (0 seconds, 37)", true},
        {0x38, "untitled_38", "Untitled (2 seconds, 38)", true},
        {0x3A, "untitled_3a", "Untitled (1 seconds, 3A)", true},
        {0x3B, "untitled_3b", "Untitled (1 seconds, 3B)", true},
        {0x3C, "untitled_3c", "Untitled (2 seconds, 3C)", true},
        {0x3D, "untitled_3d", "Untitled (2 seconds, 3D)", true},
        {0x3E, "untitled_3e", "Untitled (1 seconds, 3E)", true},
        {0x3F, "untitled_3f", "Untitled (0 seconds, 3F)", true},
    };
}

} // namespace neogecomp
