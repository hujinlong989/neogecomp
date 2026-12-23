// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Eight Man: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "stage_2_1", "Stage 2, area 1"},
        {0x22, "stage_1_1", "Stage 1, area 1"},
        {0x23, "untitled_23", "Untitled (4 seconds, 23)", true},
        {0x24, "boss_1", "Stage 1 boss"},
        {0x25, "untitled_25", "Untitled (5 seconds, 25)", true},
        {0x26, "stage_1_2", "Stage 1, area 2 and Stage 4, area 1"},
        {0x27, "stage_3_3", "Stage 3, area 3"},
        {0x28, "stage_3_2", "Stage 3, area 2"},
        {0x29, "boss_2", "Stage 2 boss"},
        {0x2A, "stage_3_1", "Stage 3, area 1"},
        {0x2B, "title", "Title"},
        {0x2C, "stage_4_3", "Stage 4, area 3"},
        {0x2D, "boss_3", "Stage 3 boss"},
        {0x2E, "boss_4", "Stage 4 boss"},
        {0x2F, "stage_4_5", "Stage 4, area 5"},
        {0x30, "warning", "Warning"},
        {0x31, "untitled_31", "Untitled (46 seconds, 31)"},
        {0x32, "stage_4_2", "Stage 4, area 2"},
        {0x33, "untitled_33", "Untitled (loops every 95 seconds, 33)"},
        {0x34, "stage_4_6", "Stage 4, area 6"},
    };
}

} // namespace neogecomp
