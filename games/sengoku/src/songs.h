// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Sengoku: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 77 seconds, 21)"},
        {0x22, "untitled_22", "Untitled (40 seconds, 22)"},
        {0x23, "stage_3", "Stage 3"},
        {0x24, "untitled_24", "Untitled (loops every 54 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 85 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 8 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 59 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 46 seconds, 28)"},
        {0x29, "stage_1", "Stage 1"},
        {0x2A, "untitled_2a", "Untitled (loops every 8 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (13 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (20 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (14 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 27 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (loops every 50 seconds, 2F)"},
        {0x33, "untitled_33", "Untitled (loops every 52 seconds, 33)"},
        {0x35, "stage_2", "Stage 2"},
        {0x36, "untitled_36", "Untitled (loops every 78 seconds, 36)"},
        {0x39, "untitled_39", "Untitled (6 seconds, 39)", true},
        {0x3A, "how_to_play", "How to play", true},
        {0x41, "untitled_41", "Untitled (loops every 80 seconds, 41)"},
        {0x44, "untitled_44", "Untitled (14 seconds, 44)"},
        {0x46, "untitled_46", "Untitled (over a minute, 46)"},
        {0x47, "untitled_47", "Untitled (loops every 87 seconds, 47)"},
        {0x48, "stage_4", "Stage 4"},
        {0x49, "untitled_49", "Untitled (loops every 48 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (loops every 32 seconds, 4A)"},
        {0x4B, "untitled_4b", "Untitled (loops every 37 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 85 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (loops every 52 seconds, 4D)"},
        {0x4E, "untitled_4e", "Untitled (loops every 52 seconds, 4E)"},
        {0x4F, "untitled_4f", "Untitled (loops every 117 seconds, 4F)"},
        {0x50, "untitled_50", "Untitled (95 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (9 seconds, 51)", true},
        {0x52, "stage_5", "Stage 5"},
        {0x53, "untitled_53", "Untitled (97 seconds, 53)"},
        {0x54, "untitled_54", "Untitled (9 seconds, 54)", true},
        {0x55, "untitled_55", "Untitled (8 seconds, 55)", true},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
