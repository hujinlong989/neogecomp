// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Voltage Fighter Gowcaizer: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (7 seconds, 20)", true},
        {0x21, "opening", "Opening"},
        {0x22, "untitled_22", "Untitled (loops every 37 seconds, 22)"},
        {0x23, "player_select", "Player select"},
        {0x24, "untitled_24", "Untitled (21 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 48 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 122 seconds, 26)"},
        {0x27, "captain_atlantis_street", "Captain Atlantis's street"},
        {0x28, "untitled_28", "Untitled (loops every 71 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 55 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 56 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 43 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (16 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 68 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 48 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 76 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 150 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 96 seconds, 31)"},
        {0x32, "won_words", "The winner's words"},
        {0x33, "untitled_33", "Untitled (loops every 16 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 70 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 32 seconds, 35)"},
        {0x36, "game_over", "Game over"},
        {0x37, "untitled_37", "Untitled (loops every 17 seconds, 37)"},
        {0x38, "continue", "Continue"},
        {0x39, "how_to_play", "How to play"},
        {0x5F, "untitled_5f", "Untitled (21 seconds, 5F)"},
    };
}

} // namespace neogecomp
