// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Digger Man: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 7 seconds, 21)"},
        {0x22, "untitled_22", "Untitled (loops every 129 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (over a minute, 23)"},
        {0x24, "untitled_24", "Untitled (3 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (6 seconds, 25)", true},
        {0x26, "untitled_26", "Untitled (loops every 58 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 31 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 54 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 134 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 166 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 38 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 35 seconds, 2C)"},
        {0x2D, "stages", "The stages"},
        {0x2E, "untitled_2e", "Untitled (loops every 112 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 70 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (over a minute, 30)"},
        {0x31, "untitled_31", "Untitled (11 seconds, 31)", true},
    };
}

} // namespace neogecomp
