// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Captain Tomaday's music, by where it plays (from the game's sound commands, each piece timed on its own).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "title", "Title"},
        {0x22, "stage_1_2", "Stages 1 and 2"},
        {0x23, "stage_3_4", "Stages 3 and 4"},
        {0x24, "stage_5", "Stage 5"},
        {0x25, "boss_1", "Boss (stage 1)"},
        {0x26, "boss_2_3", "Boss (stages 2 and 3)"},
        {0x27, "last_boss", "Last boss"},
        {0x28, "stage_clear", "Stage clear", true},
        {0x29, "untitled_29", "Untitled (loops every 7 seconds, 29)"},
        {0x2A, "how_to_play", "How to play"},
        {0x2B, "untitled_2b", "Untitled (3 seconds, 2B)", true},
        {0x2C, "game_over", "Game over", true},
        {0x2D, "untitled_2d", "Untitled (loops every 4 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 8 seconds, 2E)"},
        {0x2F, "characters", "Attract: the characters"},
        {0x30, "untitled_30", "Untitled (loops every 24 seconds, 30)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
