// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ragnagard: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (7 seconds, 20)", true},
        {0x21, "igret_gate", "Igret, the castle gate"},
        {0x23, "untitled_23", "Untitled (loops every 80 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (13 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 6 seconds, 25)"},
        {0x26, "continue", "Continue"},
        {0x27, "versus", "Versus", true},
        {0x28, "monkey_temple", "The temple of the monkeys"},
        {0x29, "won_words", "The winner's words"},
        {0x2A, "palace_gate", "The palace gate"},
        {0x2B, "character_select", "Character select"},
        {0x2C, "untitled_2c", "Untitled (loops every 27 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 71 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 6 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 47 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 70 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 48 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 36 seconds, 32)"},
        {0x33, "opening", "Opening"},
        {0x34, "untitled_34", "Untitled (67 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 3 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 56 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 11 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (loops every 4 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (100 seconds, 39)"},
        {0x5F, "untitled_5f", "Untitled (19 seconds, 5F)"},
    };
}

} // namespace neogecomp
