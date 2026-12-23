// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Janshin Densetsu: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "title", "Title"},
        {0x22, "untitled_22", "Untitled (loops every 47 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (2 seconds, 23)", true},
        {0x24, "characters", "The characters", true},
        {0x25, "untitled_25", "Untitled (loops every 23 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (6 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (loops every 69 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (6 seconds, 28)", true},
        {0x29, "untitled_29", "Untitled (6 seconds, 29)", true},
        {0x2A, "untitled_2a", "Untitled (loops every 23 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 90 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 34 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (4 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (loops every 44 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 44 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 23 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (2 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (loops every 33 seconds, 32)"},
        {0x33, "battle_begins", "A battle begins"},
        {0x34, "start", "Start pressed"},
        {0x35, "untitled_35", "Untitled (loops every 55 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 55 seconds, 36)"},
        {0x37, "walk", "The walk"},
        {0x38, "untitled_38", "Untitled (over a minute, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 12 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 32 seconds, 3A)"},
        {0x3B, "village", "The village"},
        {0x3C, "untitled_3c", "Untitled (loops every 67 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (loops every 8 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (loops every 90 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (loops every 72 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (loops every 4 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (loops every 32 seconds, 41)"},
        {0x42, "untitled_42", "Untitled (loops every 85 seconds, 42)"},
        {0x43, "untitled_43", "Untitled (21 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (over a minute, 44)"},
        {0x45, "untitled_45", "Untitled (loops every 106 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 47 seconds, 46)"},
        {0x47, "untitled_47", "Untitled (loops every 33 seconds, 47)"},
        {0x48, "mode_select", "Mode select"},
        {0x49, "untitled_49", "Untitled (loops every 40 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (loops every 40 seconds, 4A)"},
        {0x4B, "untitled_4b", "Untitled (loops every 27 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 27 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (loops every 113 seconds, 4D)"},
        {0x4E, "untitled_4e", "Untitled (loops every 77 seconds, 4E)"},
        {0x4F, "spells", "The book of spells"},
        {0x50, "untitled_50", "Untitled (36 seconds, 50)"},
        {0x52, "untitled_52", "Untitled (over a minute, 52)"},
        {0x57, "untitled_57", "Untitled (0 seconds, 57)", true},
        {0x58, "untitled_58", "Untitled (0 seconds, 58)", true},
        {0x59, "untitled_59", "Untitled (0 seconds, 59)", true},
        {0x5A, "untitled_5a", "Untitled (0 seconds, 5A)", true},
        {0x5B, "untitled_5b", "Untitled (0 seconds, 5B)", true},
        {0x5C, "untitled_5c", "Untitled (0 seconds, 5C)", true},
        {0x5D, "untitled_5d", "Untitled (0 seconds, 5D)", true},
        {0x5E, "untitled_5e", "Untitled (0 seconds, 5E)", true},
        {0x5F, "untitled_5f", "Untitled (8 seconds, 5F)", true},
    };
}

} // namespace neogecomp
