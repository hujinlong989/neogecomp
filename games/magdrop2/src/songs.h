// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Magical Drop II: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x01, "how_to_play", "How to play"},
        {0x02, "mode_select", "Mode select"},
        {0x03, "briefing", "Before the game"},
        {0x04, "untitled_04", "Untitled (loops every 22 seconds, 04)"},
        {0x05, "untitled_05", "Untitled (loops every 18 seconds, 05)"},
        {0x06, "untitled_06", "Untitled (over a minute, 06)"},
        {0x07, "untitled_07", "Untitled (loops every 178 seconds, 07)"},
        {0x08, "untitled_08", "Untitled (loops every 26 seconds, 08)"},
        {0x09, "untitled_09", "Untitled (loops every 31 seconds, 09)"},
        {0x0B, "untitled_0b", "Untitled (4 seconds, 0B)", true},
        {0x0C, "untitled_0c", "Untitled (4 seconds, 0C)", true},
        {0x0D, "untitled_0d", "Untitled (4 seconds, 0D)", true},
        {0x0E, "untitled_0e", "Untitled (6 seconds, 0E)", true},
        {0x0F, "untitled_0f", "Untitled (loops every 181 seconds, 0F)"},
        {0x10, "untitled_10", "Untitled (loops every 27 seconds, 10)"},
        {0x11, "puzzle", "Puzzle mode"},
        {0x12, "untitled_12", "Untitled (loops every 70 seconds, 12)"},
        {0x13, "untitled_13", "Untitled (loops every 42 seconds, 13)"},
        {0x14, "untitled_14", "Untitled (loops every 178 seconds, 14)"},
        {0x15, "untitled_15", "Untitled (loops every 106 seconds, 15)"},
        {0x16, "untitled_16", "Untitled (loops every 131 seconds, 16)"},
        {0x17, "untitled_17", "Untitled (loops every 43 seconds, 17)"},
        {0x18, "untitled_18", "Untitled (7 seconds, 18)", true},
        {0x19, "opening", "Opening"},
        {0x1A, "untitled_1a", "Untitled (26 seconds, 1A)"},
    };
}

} // namespace neogecomp
