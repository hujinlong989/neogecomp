// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Gururin: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 7 seconds, 21)"},
        {0x22, "untitled_22", "Untitled (loops every 129 seconds, 22)"},
        {0x23, "continue", "Continue"},
        {0x24, "untitled_24", "Untitled (3 seconds, 24)", true},
        {0x25, "game_over", "Game over", true},
        {0x26, "opponent_5", "Fifth opponent"},
        {0x27, "opponent_3", "Third opponent"},
        {0x28, "opponent_2", "Second opponent"},
        {0x29, "opponent_8", "Last opponent"},
        {0x2A, "opponent_7", "Seventh opponent"},
        {0x2B, "opponent_4", "Fourth opponent"},
        {0x2C, "untitled_2c", "Untitled (loops every 35 seconds, 2C)"},
        {0x2D, "opponent_1", "First opponent"},
        {0x2E, "opponent_6", "Sixth opponent"},
        {0x2F, "levels", "The levels"},
        {0x30, "opening", "Opening"},
        {0x31, "untitled_31", "Untitled (11 seconds, 31)", true},
    };
}

} // namespace neogecomp
