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
    };
}

} // namespace neogecomp
