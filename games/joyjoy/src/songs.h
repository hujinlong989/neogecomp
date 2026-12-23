// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Puzzled: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x23, "untitled_23", "Untitled (loops every 39 seconds, 23)"},
        {0x25, "player_select", "Player select"},
        {0x26, "stage_1", "Stage 1"},
        {0x27, "untitled_27", "Untitled (loops every 3 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 13 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 89 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 42 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 2 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 2 seconds, 2C)"},
        {0x2D, "lost", "The tower is full", true},
        {0x2E, "untitled_2e", "Untitled (4 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (loops every 25 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (3 seconds, 30)", true},
        {0x32, "untitled_32", "Untitled (loops every 25 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 35 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 25 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 43 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 46 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 33 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (loops every 30 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 22 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 21 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 27 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (loops every 36 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (loops every 23 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (loops every 20 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (loops every 6 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (loops every 36 seconds, 40)"},
        {0x41, "floor_clear", "Floor clear"},
        {0x42, "continue", "Continue"},
        {0x43, "opening", "Opening"},
        {0x44, "demonstration", "Demonstration"},
        {0x45, "untitled_45", "Untitled (loops every 26 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 29 seconds, 46)"},
        {0x47, "title", "Title", true},
        {0x48, "untitled_48", "Untitled (loops every 23 seconds, 48)"},
        {0x49, "untitled_49", "Untitled (loops every 18 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (loops every 11 seconds, 4A)"},
        {0x4C, "untitled_4c", "Untitled (loops every 37 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (loops every 33 seconds, 4D)"},
        {0x4F, "untitled_4f", "Untitled (loops every 54 seconds, 4F)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
