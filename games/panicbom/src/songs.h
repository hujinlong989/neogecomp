// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Panic Bomber: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "title", "Title"},
        {0x22, "opponent_card", "Opponent card", true},
        {0x23, "ready", "Ready", true},
        {0x24, "untitled_24", "Untitled (loops every 23 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (4 seconds, 25)", true},
        {0x26, "lost", "Match lost", true},
        {0x27, "untitled_27", "Untitled (2 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (loops every 45 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (167 seconds, 29)"},
        {0x2A, "tower_high", "The tower is high"},
        {0x2B, "untitled_2b", "Untitled (4 seconds, 2B)", true},
        {0x2C, "untitled_2c", "Untitled (loops every 9 seconds, 2C)"},
        {0x2D, "game_over", "Game over", true},
        {0x2E, "opponent_choice", "The opponent is chosen"},
        {0x2F, "untitled_2f", "Untitled (loops every 6 seconds, 2F)"},
        {0x30, "opponent_1", "First opponent"},
        {0x31, "opponent_5", "Fifth opponent"},
        {0x32, "opponent_3", "Third opponent"},
        {0x33, "opponent_4", "Fourth opponent"},
        {0x34, "opponent_2", "Second opponent"},
        {0x35, "opponent_6", "Sixth opponent"},
        {0x36, "opponent_7", "Seventh opponent"},
        {0x37, "opponent_9", "Last opponent"},
        {0x38, "untitled_38", "Untitled (loops every 35 seconds, 38)"},
        {0x39, "opponent_8", "Eighth opponent"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
