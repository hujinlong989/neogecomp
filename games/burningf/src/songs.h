// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Burning Fight: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "stage_1", "Stage 1"},
        {0x22, "stage_2", "Stage 2"},
        {0x23, "untitled_23", "Untitled (loops every 19 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (3 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (loops every 5 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (4 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (loops every 20 seconds, 27)"},
        {0x29, "select", "Choosing a character"},
        {0x2A, "how_to_play", "How to play", true},
        {0x2B, "stage_3", "Stage 3"},
        {0x2C, "untitled_2c", "Untitled (loops every 58 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 15 seconds, 2D)"},
        {0x2E, "stage_3_later", "Stage 3, further on"},
        {0x30, "untitled_30", "Untitled (4 seconds, 30)", true},
        {0x32, "stage_4", "Stage 4"},
        {0x35, "stage_2_later", "Stage 2, further on"},
        {0x36, "untitled_36", "Untitled (loops every 24 seconds, 36)"},
        {0x38, "stage_5", "Stage 5"},
        {0x3B, "untitled_3b", "Untitled (loops every 63 seconds, 3B)"},
        {0x3C, "stage_5_later", "Stage 5, further on"},
        {0x3D, "untitled_3d", "Untitled (43 seconds, 3D)"},
        {0x3F, "untitled_3f", "Untitled (loops every 19 seconds, 3F)"},
        {0x46, "untitled_46", "Untitled (4 seconds, 46)", true},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
