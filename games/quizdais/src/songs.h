// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Quiz Daisousa Sen: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "opening", "Opening"},
        {0x22, "untitled_22", "Untitled (loops every 40 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 3 seconds, 23)"},
        {0x24, "mode_select", "Mode select"},
        {0x25, "untitled_25", "Untitled (loops every 71 seconds, 25)"},
        {0x29, "untitled_29", "Untitled (loops every 28 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 28 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 75 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 62 seconds, 2C)"},
        {0x2E, "untitled_2e", "Untitled (loops every 18 seconds, 2E)"},
        {0x2F, "client", "The client's story"},
        {0x30, "untitled_30", "Untitled (loops every 85 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 48 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 14 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 78 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 26 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 36 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 26 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (2 seconds, 37)", true},
        {0x38, "untitled_38", "Untitled (loops every 12 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (loops every 14 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 85 seconds, 3A)"},
        {0x3B, "story_title", "Story mode begins", true},
        {0x3C, "untitled_3c", "Untitled (3 seconds, 3C)", true},
        {0x3D, "untitled_3d", "Untitled (loops every 43 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (loops every 17 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (loops every 62 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (36 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (loops every 35 seconds, 41)"},
        {0x42, "untitled_42", "Untitled (loops every 2 seconds, 42)"},
        {0x43, "untitled_43", "Untitled (loops every 35 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (loops every 2 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (loops every 8 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 2 seconds, 46)"},
        {0x47, "board_game", "Board game mode", true},
        {0x49, "untitled_49", "Untitled (loops every 12 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (loops every 3 seconds, 4A)"},
        {0x4B, "untitled_4b", "Untitled (loops every 49 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 14 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (loops every 15 seconds, 4D)"},
        {0x4E, "untitled_4e", "Untitled (loops every 7 seconds, 4E)"},
        {0x4F, "untitled_4f", "Untitled (loops every 35 seconds, 4F)"},
        {0x50, "untitled_50", "Untitled (loops every 12 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (loops every 57 seconds, 51)"},
        {0x52, "untitled_52", "Untitled (loops every 49 seconds, 52)"},
        {0x53, "untitled_53", "Untitled (loops every 4 seconds, 53)"},
        {0x54, "untitled_54", "Untitled (loops every 33 seconds, 54)"},
        {0x55, "untitled_55", "Untitled (loops every 18 seconds, 55)"},
        {0x56, "untitled_56", "Untitled (loops every 122 seconds, 56)"},
        {0x57, "untitled_57", "Untitled (loops every 34 seconds, 57)"},
        {0x5A, "board_question", "A question in board game mode"},
        {0x5B, "untitled_5b", "Untitled (79 seconds, 5B)"},
        {0x5C, "untitled_5c", "Untitled (loops every 8 seconds, 5C)"},
        {0x5D, "mafia", "The mafia"},
        {0x5E, "untitled_5e", "Untitled (loops every 8 seconds, 5E)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
