// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Power Spikes II: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (7 seconds, 20)", true},
        {0x21, "logo", "Video System logo", true},
        {0x22, "opening", "Opening"},
        {0x23, "league_select", "League select"},
        {0x24, "untitled_24", "Untitled (3 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (5 seconds, 25)", true},
        {0x26, "untitled_26", "Untitled (5 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (6 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (3 seconds, 28)", true},
        {0x29, "untitled_29", "Untitled (4 seconds, 29)", true},
        {0x2A, "untitled_2a", "Untitled (3 seconds, 2A)", true},
        {0x2B, "untitled_2b", "Untitled (loops every 26 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 26 seconds, 2C)"},
        {0x2D, "continue", "Continue"},
        {0x2E, "untitled_2e", "Untitled (over a minute, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 51 seconds, 2F)"},
        {0x30, "match", "A match"},
        {0x31, "untitled_31", "Untitled (loops every 116 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 141 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 75 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (over a minute, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 74 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 62 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 20 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (loops every 42 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 28 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 67 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 32 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (21 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (21 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (21 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (21 seconds, 3F)"},
    };
}

} // namespace neogecomp
