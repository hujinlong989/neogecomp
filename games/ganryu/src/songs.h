// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ganryu: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "stage_5", "Stage 5"},
        {0x22, "boss", "Boss"},
        {0x23, "stage_2", "Stage 2"},
        {0x24, "stage_3", "Stage 3"},
        {0x25, "stage_4", "Stage 4"},
        {0x26, "stage_1", "Stage 1"},
        {0x27, "untitled_27", "Untitled (loops every 129 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 89 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 125 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (6 seconds, 2A)", true},
    };
}

} // namespace neogecomp
