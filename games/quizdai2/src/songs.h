// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Quiz Meitantei Neo & Geo: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "office", "The professor's office"},
        {0x22, "untitled_22", "Untitled (loops every 22 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 8 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 8 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 14 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 41 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 41 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (4 seconds, 28)", true},
        {0x29, "untitled_29", "Untitled (loops every 11 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 18 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 14 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 2 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 3 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 48 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 18 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 8 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (7 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (loops every 9 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 14 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 7 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 55 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 92 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 29 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (loops every 60 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 26 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 7 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 26 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (loops every 26 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (3 seconds, 3D)", true},
        {0x3E, "subject_select", "Subject select"},
        {0x3F, "untitled_3f", "Untitled (loops every 9 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (loops every 71 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (loops every 32 seconds, 41)"},
        {0x42, "untitled_42", "Untitled (loops every 107 seconds, 42)"},
        {0x43, "untitled_43", "Untitled (loops every 8 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (loops every 25 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (loops every 29 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 15 seconds, 46)"},
        {0x47, "untitled_47", "Untitled (loops every 14 seconds, 47)"},
        {0x48, "how_to_play", "How to play"},
        {0x49, "untitled_49", "Untitled (loops every 29 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (loops every 21 seconds, 4A)"},
        {0x4B, "untitled_4b", "Untitled (loops every 11 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 2 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (loops every 63 seconds, 4D)"},
        {0x4E, "untitled_4e", "Untitled (loops every 4 seconds, 4E)"},
        {0x4F, "untitled_4f", "Untitled (loops every 96 seconds, 4F)"},
        {0x50, "untitled_50", "Untitled (4 seconds, 50)", true},
        {0x51, "untitled_51", "Untitled (4 seconds, 51)", true},
        {0x52, "untitled_52", "Untitled (loops every 19 seconds, 52)"},
        {0x53, "untitled_53", "Untitled (loops every 4 seconds, 53)"},
        {0x54, "untitled_54", "Untitled (loops every 22 seconds, 54)"},
        {0x55, "opening", "Opening", true},
        {0x56, "untitled_56", "Untitled (loops every 26 seconds, 56)"},
        {0x57, "untitled_57", "Untitled (loops every 73 seconds, 57)"},
        {0x58, "untitled_58", "Untitled (loops every 15 seconds, 58)"},
        {0x59, "game_over", "Game over", true},
        {0x5A, "untitled_5a", "Untitled (loops every 19 seconds, 5A)"},
        {0x5B, "untitled_5b", "Untitled (loops every 4 seconds, 5B)"},
        {0x5C, "untitled_5c", "Untitled (13 seconds, 5C)", true},
        {0x5D, "untitled_5d", "Untitled (loops every 25 seconds, 5D)"},
        {0x5E, "untitled_5e", "Untitled (2 seconds, 5E)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
