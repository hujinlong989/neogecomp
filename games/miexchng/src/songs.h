// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Money Puzzle Exchanger: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "stage_7", "Stage 7"},
        {0x22, "stages_1_2", "Stages 1 and 2"},
        {0x23, "mode_select", "Mode select"},
        {0x24, "versus", "Versus", true},
        {0x25, "round_over", "Round over"},
        {0x26, "game_over", "Game over", true},
        {0x27, "stages_3_6", "Stages 3 to 6"},
        {0x28, "untitled_28", "Untitled (1 seconds, 28)", true},
        {0x29, "opening", "Opening", true},
        {0x2A, "player_select", "Player select"},
        {0x2B, "continue", "Continue"},
        {0x30, "untitled_30", "Untitled (loops every 69 seconds, 30)"},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
