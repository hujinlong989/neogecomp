// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Bang Bang Busters: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "title", "Title", true},
        {0x22, "player_select", "Character select"},
        {0x23, "story", "The story"},
        {0x24, "stage_3", "Stage 3"},
        {0x25, "stage_6", "Stage 6"},
        {0x26, "stage_4", "Stage 4"},
        {0x27, "stage_5", "Stage 5"},
        {0x28, "stage_2", "Stage 2"},
        {0x29, "untitled_29", "Untitled (loops every 42 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 28 seconds, 2A)"},
        {0x2B, "stage_1", "Stage 1"},
        {0x2C, "untitled_2c", "Untitled (loops every 43 seconds, 2C)"},
        {0x2D, "stage_7", "Stage 7"},
        {0x2E, "world_map", "World map"},
        {0x2F, "untitled_2f", "Untitled (2 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (3 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (6 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (2 seconds, 32)", true},
        {0x33, "boss", "Boss stage"},
        {0x34, "talk", "After the boss"},
        {0x35, "untitled_35", "Untitled (over a minute, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 37 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 2 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (64 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 10 seconds, 39)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
