// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Cyber-Lip: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 10 seconds, 21)"},
        {0x23, "untitled_23", "Untitled (loops every 23 seconds, 23)"},
        {0x24, "boss_6", "Stage 6 boss"},
        {0x26, "stage_6", "Stage 6"},
        {0x27, "untitled_27", "Untitled (loops every 68 seconds, 27)"},
        {0x28, "boss_4", "Stage 4 boss"},
        {0x29, "stage_3", "Stage 3"},
        {0x2A, "stage_2", "Stage 2"},
        {0x2B, "boss_3", "Stage 3 boss"},
        {0x2C, "stage_7", "Stage 7"},
        {0x2D, "untitled_2d", "Untitled (loops every 56 seconds, 2D)"},
        {0x2E, "stage_4", "Stage 4"},
        {0x2F, "boss_5", "Stage 5 boss"},
        {0x31, "untitled_31", "Untitled (12 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (loops every 4 seconds, 32)"},
        {0x33, "boss_2", "Stage 2 boss"},
        {0x34, "untitled_34", "Untitled (loops every 64 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 50 seconds, 35)"},
        {0x36, "stage_5", "Stage 5"},
        {0x37, "untitled_37", "Untitled (14 seconds, 37)"},
        {0x3B, "untitled_3b", "Untitled (30 seconds, 3B)"},
        {0x3C, "briefing", "The way in"},
        {0x3D, "untitled_3d", "Untitled (6 seconds, 3D)", true},
        {0x3E, "untitled_3e", "Untitled (8 seconds, 3E)", true},
        {0x40, "lift", "The lift"},
        {0x42, "boss_1", "Stage 1 boss"},
        {0x45, "untitled_45", "Untitled (loops every 43 seconds, 45)"},
        {0x46, "stage_1", "Stage 1"},
        {0x47, "untitled_47", "Untitled (89 seconds, 47)"},
        {0x48, "untitled_48", "Untitled (75 seconds, 48)"},
        {0x4A, "opening", "Opening"},
        {0x4B, "untitled_4b", "Untitled (loops every 29 seconds, 4B)"},
        {0x4C, "boss_7", "Stage 7 boss"},
        {0x4E, "game_over", "Game over", true},
    };
}

} // namespace neogecomp
