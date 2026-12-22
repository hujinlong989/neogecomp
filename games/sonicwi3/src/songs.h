// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aero Fighters 3: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Each is named by the screen or stage it is asked for in, seen as the game is played; the ones after the last boss go by
// their lengths, timed on the sound program run on its own.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "video_system_logo", "Video System logo", true},
        {0x21, "opening", "Opening"},
        {0x22, "player_select", "Player select"},
        {0x23, "untitled_23", "Untitled (3 seconds)", true},
        {0x24, "tokyo", "Tokyo"},
        {0x25, "germany", "Germany"},
        {0x26, "africa", "Africa"},
        {0x27, "bonus_stage_3", "Bonus stage 3"},
        {0x28, "grand_canyon", "Grand Canyon"},
        {0x29, "london", "London"},
        {0x2A, "london_stage_5", "London (stage 5)"},
        {0x2B, "ussr", "USSR"},
        {0x2C, "panama", "Panama"},
        {0x2D, "bonus_stage_6", "Bonus stage 6"},
        {0x2E, "africa_stage_7", "Africa (stage 7)"},
        {0x2F, "asia", "Asia"},
        {0x30, "france", "France"},
        {0x31, "deep_sea", "Deep sea"},
        {0x32, "moon", "Moon"},
        {0x33, "untitled_33", "Untitled"},
        {0x34, "boss", "Boss"},
        {0x35, "last_boss", "Last boss"},
        {0x36, "last_boss_another", "Last boss (another)"},
        {0x37, "stage_clear", "Stage clear", true},
        {0x38, "untitled_38", "Untitled"},
        {0x39, "ending", "Ending", true},
    };
}

} // namespace neogecomp
