// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Fight Fever: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (9 seconds, 20)", true},
        {0x21, "untitled_21", "Untitled (over a minute, 21)"},
        {0x22, "untitled_22", "Untitled (loops every 58 seconds, 22)"},
        {0x23, "han_baedal", "Han Baedal, the river"},
        {0x24, "untitled_24", "Untitled (loops every 84 seconds, 24)"},
        {0x25, "opening", "Opening"},
        {0x26, "untitled_26", "Untitled (loops every 111 seconds, 26)"},
        {0x27, "player_select", "Player select"},
        {0x28, "untitled_28", "Untitled (loops every 4 seconds, 28)"},
        {0x29, "continue", "Continue"},
        {0x2A, "untitled_2a", "Untitled (loops every 8 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (18 seconds, 2B)"},
        {0x2C, "game_over", "Game over"},
        {0x2D, "how_to_play", "How to play"},
        {0x2E, "untitled_2e", "Untitled (40 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (14 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 45 seconds, 30)"},
        {0x31, "miyuki", "Miyuki, the station"},
        {0x32, "untitled_32", "Untitled (loops every 44 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 4 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 64 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 60 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 8 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 8 seconds, 37)"},
        {0x41, "world_map", "World map"},
        {0x5F, "untitled_5f", "Untitled (19 seconds, 5F)"},
    };
}

} // namespace neogecomp
