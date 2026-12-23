// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Zupapa!: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "world_5", "World 5"},
        {0x22, "world_1", "Worlds 1 and 6"},
        {0x24, "world_2", "World 2"},
        {0x25, "untitled_25", "Untitled (loops every 4 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (8 seconds, 26)", true},
        {0x27, "world_8", "World 8"},
        {0x28, "untitled_28", "Untitled (loops every 65 seconds, 28)"},
        {0x29, "world_4", "World 4"},
        {0x2A, "untitled_2a", "Untitled (loops every 2 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 68 seconds, 2B)"},
        {0x2C, "world_3", "World 3"},
        {0x2D, "untitled_2d", "Untitled (loops every 60 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 166 seconds, 2E)"},
        {0x2F, "demonstration", "Demonstration"},
        {0x32, "untitled_32", "Untitled (loops every 4 seconds, 32)"},
        {0x33, "world_7", "World 7"},
        {0x34, "untitled_34", "Untitled (loops every 7 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 68 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 62 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (5 seconds, 37)", true},
        {0x38, "world_select", "World select"},
        {0x39, "untitled_39", "Untitled (loops every 30 seconds, 39)"},
        {0x3A, "how_to_play", "How to play", true},
        {0x3B, "untitled_3b", "Untitled (18 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (loops every 58 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (loops every 4 seconds, 3D)"},
        {0x3E, "opening", "Opening", true},
        {0x5E, "untitled_5e", "Untitled (2 seconds, 5E)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
