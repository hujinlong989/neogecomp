// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Robo Army: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 49 seconds, 21)"},
        {0x22, "boss", "Boss"},
        {0x23, "stage_1", "Stage 1"},
        {0x24, "how_to_play", "How to play", true},
        {0x25, "stage_4", "Stage 4"},
        {0x26, "stage_2", "Stage 2"},
        {0x27, "story", "The story begins"},
        {0x28, "stage_3", "Stage 3"},
        {0x2B, "stage_6", "Stage 6"},
        {0x2C, "untitled_2c", "Untitled (78 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (4 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (4 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (loops every 40 seconds, 2F)"},
        {0x58, "stage_5", "Stage 5"},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
