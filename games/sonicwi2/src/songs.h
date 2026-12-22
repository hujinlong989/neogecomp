// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aero Fighters 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Each is named by the screen or stage it is asked for in, seen as the game is played; the ones after the last boss go by
// their lengths, timed on the sound program run on its own.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "video_system_logo", "Video System logo", true},
        {0x21, "opening", "Opening", true},
        {0x22, "player_select", "Player select"},
        {0x23, "stage_1", "Stage 1"},
        {0x24, "stage_5", "Stage 5"},
        {0x25, "stage_3", "Stage 3"},
        {0x26, "stage_2", "Stage 2"},
        {0x27, "stage_4", "Stage 4"},
        {0x28, "stage_7", "Stage 7"},
        {0x29, "stage_6", "Stage 6"},
        {0x2A, "stage_8", "Stage 8"},
        {0x2B, "stage_9", "Stage 9"},
        {0x2C, "boss", "Boss"},
        {0x2D, "stage_10", "Stage 10"},
        {0x2E, "last_boss", "Last boss"},
        {0x2F, "last_boss_second_form", "Last boss, second form"},
        {0x30, "last_boss_second_form_another", "Last boss, second form (another)"},
        {0x31, "before_a_stage", "Before a stage", true},
        {0x32, "name_entry", "Name entry", true},
        {0x33, "ending_1", "Ending 1", true},
        {0x34, "ending_2", "Ending 2", true},
        {0x35, "ending_3", "Ending 3", true},
        {0x36, "ending_4", "Ending 4", true},
        {0x37, "ending_5", "Ending 5", true},
        {0x38, "ending_6", "Ending 6", true},
        {0x39, "ending_7", "Ending 7", true},
        {0x3A, "ending_8", "Ending 8", true},
        {0x3B, "ending_9", "Ending 9", true},
        {0x3C, "ending_10", "Ending 10", true},
        {0x3D, "ending_11", "Ending 11", true},
        {0x3E, "ending_12", "Ending 12", true},
        {0x3F, "untitled_3f", "Untitled (7 seconds)", true},
    };
}

} // namespace neogecomp
