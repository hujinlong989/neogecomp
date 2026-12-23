// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pochi and Nyaa: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (3 seconds, 20)", true},
        {0x21, "mode_select", "Mode select"},
        {0x22, "how_to_play", "How to play"},
        {0x23, "stages_2_4", "Stages 2 and 4"},
        {0x24, "stages_3_7", "Stages 3 and 7"},
        {0x25, "untitled_25", "Untitled (over a minute, 25)"},
        {0x26, "story", "The story"},
        {0x27, "stage_1", "Stage 1"},
        {0x28, "stage_6", "Stage 6"},
        {0x29, "stage_5", "Stage 5"},
        {0x2A, "untitled_2a", "Untitled (loops every 25 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 17 seconds, 2B)"},
        {0x2C, "continue", "Continue"},
        {0x2D, "untitled_2d", "Untitled (49 seconds, 2D)"},
        {0x2E, "opening", "Opening"},
    };
}

} // namespace neogecomp
