// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Riding Hero: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "name", "Name entry"},
        {0x22, "untitled_22", "Untitled (loops every 4 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 41 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 24 seconds, 24)"},
        {0x26, "untitled_26", "Untitled (loops every 4 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 9 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 12 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 5 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (13 seconds, 2A)"},
        {0x2B, "opening", "Opening", true},
        {0x2C, "untitled_2c", "Untitled (loops every 61 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 61 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (4 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (1 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (loops every 37 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 37 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 4 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 5 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 176 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (139 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (3 seconds, 36)", true},
        {0x38, "untitled_38", "Untitled (47 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 5 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 11 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 7 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (4 seconds, 3C)", true},
        {0x3D, "untitled_3d", "Untitled (loops every 28 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (loops every 66 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (loops every 29 seconds, 3F)"},
        {0x40, "apartment", "The rider's room"},
        {0x42, "untitled_42", "Untitled (loops every 5 seconds, 42)"},
        {0x44, "untitled_44", "Untitled (loops every 4 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (loops every 7 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 48 seconds, 46)"},
        {0x48, "untitled_48", "Untitled (loops every 2 seconds, 48)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
