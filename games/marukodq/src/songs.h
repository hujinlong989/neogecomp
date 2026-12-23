// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Chibi Maruko-chan Deluxe Quiz: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "how_to_play", "The characters explained"},
        {0x22, "untitled_22", "Untitled (loops every 13 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 32 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 32 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 54 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (83 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 38 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 38 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 26 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 26 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 15 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 25 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 25 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 76 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 25 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (loops every 20 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 29 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 29 seconds, 32)"},
        {0x33, "quota_clear", "Quota cleared", true},
        {0x34, "untitled_34", "Untitled (loops every 4 seconds, 34)"},
        {0x35, "continue", "Continue", true},
        {0x36, "game_over", "Game over", true},
        {0x37, "untitled_37", "Untitled (loops every 53 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (loops every 53 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 16 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 16 seconds, 3A)"},
        {0x3B, "stage_2", "Stage 2"},
        {0x3C, "stage_4", "Stage 4"},
        {0x3D, "stage_1", "Stage 1"},
        {0x3E, "stage_3", "Stage 3"},
        {0x3F, "untitled_3f", "Untitled (loops every 8 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (7 seconds, 40)", true},
        {0x41, "opening", "Opening"},
        {0x42, "untitled_42", "Untitled (loops every 9 seconds, 42)"},
        {0x43, "untitled_43", "Untitled (loops every 15 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (loops every 15 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (loops every 21 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 21 seconds, 46)"},
        {0x47, "untitled_47", "Untitled (loops every 12 seconds, 47)"},
        {0x48, "untitled_48", "Untitled (loops every 12 seconds, 48)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
