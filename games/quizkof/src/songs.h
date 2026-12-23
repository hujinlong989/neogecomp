// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Quiz King of Fighters: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x22, "opening", "Opening"},
        {0x23, "untitled_23", "Untitled (loops every 8 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 7 seconds, 24)"},
        {0x25, "player_select", "Player select"},
        {0x29, "continue", "Continue"},
        {0x2A, "game_over", "Game over", true},
        {0x2B, "untitled_2b", "Untitled (loops every 119 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 2 seconds, 2C)"},
        {0x2D, "map_1", "Map, chapter 1"},
        {0x2E, "map_2", "Map, chapter 2"},
        {0x2F, "map_3", "Map, chapter 3"},
        {0x30, "chapter", "Chapter title", true},
        {0x31, "quota_clear", "Quota cleared", true},
        {0x32, "untitled_32", "Untitled (loops every 4 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 12 seconds, 33)"},
        {0x35, "untitled_35", "Untitled (32 seconds, 35)"},
        {0x37, "tournament", "The tournament", true},
        {0x38, "untitled_38", "Untitled (loops every 3 seconds, 38)"},
        {0x39, "untitled_39", "Untitled (16 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 105 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 112 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (3 seconds, 3C)", true},
        {0x40, "rival_1", "A rival, chapter 1"},
        {0x41, "untitled_41", "Untitled (loops every 24 seconds, 41)"},
        {0x42, "untitled_42", "Untitled (loops every 34 seconds, 42)"},
        {0x44, "untitled_44", "Untitled (loops every 33 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (loops every 36 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 29 seconds, 46)"},
        {0x47, "untitled_47", "Untitled (loops every 14 seconds, 47)"},
        {0x48, "untitled_48", "Untitled (22 seconds, 48)"},
        {0x49, "untitled_49", "Untitled (loops every 31 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (loops every 33 seconds, 4A)"},
        {0x4B, "untitled_4b", "Untitled (loops every 53 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 41 seconds, 4C)"},
        {0x4E, "untitled_4e", "Untitled (loops every 74 seconds, 4E)"},
        {0x4F, "untitled_4f", "Untitled (loops every 33 seconds, 4F)"},
        {0x50, "untitled_50", "Untitled (loops every 5 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (loops every 17 seconds, 51)"},
        {0x52, "untitled_52", "Untitled (loops every 14 seconds, 52)"},
        {0x54, "untitled_54", "Untitled (loops every 21 seconds, 54)"},
        {0x55, "untitled_55", "Untitled (loops every 71 seconds, 55)"},
        {0x56, "tournament_match", "A tournament match"},
        {0x57, "untitled_57", "Untitled (loops every 13 seconds, 57)"},
        {0x58, "rival_2", "A rival, chapter 2"},
        {0x59, "rival_3", "A rival, chapter 3"},
        {0x5A, "untitled_5a", "Untitled (loops every 48 seconds, 5A)"},
        {0x5B, "untitled_5b", "Untitled (loops every 16 seconds, 5B)"},
        {0x5C, "untitled_5c", "Untitled (6 seconds, 5C)", true},
        {0x5D, "untitled_5d", "Untitled (loops every 20 seconds, 5D)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
