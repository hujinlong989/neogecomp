// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Combat: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "how_to_play", "How to play and Stage 4"},
        {0x05, "opening", "Opening"},
        {0x06, "stage_1", "Stage 1"},
        {0x07, "stage_2", "Stage 2"},
        {0x08, "stage_3", "Stage 3"},
        {0x09, "untitled_09", "Untitled (loops every 29 seconds, 09)"},
        {0x0A, "untitled_0a", "Untitled (3 seconds, 0A)", true},
        {0x0B, "stage_7", "Stage 7"},
        {0x0C, "untitled_0c", "Untitled (158 seconds, 0C)"},
        {0x0D, "stage_5", "Stage 5"},
        {0x0E, "untitled_0e", "Untitled (6 seconds, 0E)", true},
        {0x0F, "untitled_0f", "Untitled (15 seconds, 0F)"},
        {0x10, "untitled_10", "Untitled (4 seconds, 10)", true},
        {0x11, "untitled_11", "Untitled (loops every 92 seconds, 11)"},
        {0x12, "untitled_12", "Untitled (loops every 43 seconds, 12)"},
        {0x13, "stage_6", "Stage 6"},
        {0x14, "best", "Best ninjas"},
        {0x15, "untitled_15", "Untitled (loops every 42 seconds, 15)"},
        {0x16, "title", "Title"},
        {0x17, "untitled_17", "Untitled (28 seconds, 17)"},
        {0x18, "second_2", "Stage 2, second scene"},
        {0x19, "untitled_19", "Untitled (loops every 18 seconds, 19)"},
        {0x1A, "untitled_1a", "Untitled (loops every 46 seconds, 1A)"},
        {0x1B, "second_4_5", "Stages 4 and 5, second scene"},
        {0x1C, "second_1_3", "Stages 1 and 3, second scene"},
        {0x3E, "untitled_3e", "Untitled (21 seconds, 3E)"},
    };
}

} // namespace neogecomp
