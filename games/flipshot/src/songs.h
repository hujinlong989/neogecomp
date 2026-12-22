// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Battle Flip Shot: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "title", "Title"},
        {0x22, "select", "Player select"},
        {0x23, "untitled_23", "Untitled (loops every 3 seconds, 23)"},
        {0x24, "round_1", "First round"},
        {0x25, "round_2", "Second round"},
        {0x26, "characters", "Opening: the characters"},
        {0x27, "untitled_27", "Untitled (loops every 73 seconds, 27)"},
        {0x28, "how_to_play", "How to play"},
        {0x29, "untitled_29", "Untitled (loops every 7 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (3 seconds, 2A)", true},
        {0x2B, "untitled_2b", "Untitled (loops every 19 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (2 seconds, 2C)", true},
        {0x2D, "round_won", "Round won", true},
        {0x2E, "untitled_2e", "Untitled (3 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (2 seconds, 2F)", true},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
