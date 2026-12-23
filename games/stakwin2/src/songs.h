// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Stakes Winner 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "classic_presented", "A classic race presented", true},
        {0x23, "race_presented", "A race presented"},
        {0x24, "untitled_24", "Untitled (9 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (14 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (13 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (13 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (15 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (14 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (18 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (13 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 28 seconds, 2C)"},
        {0x2D, "continue", "Continue", true},
        {0x2E, "race", "The race"},
        {0x2F, "untitled_2f", "Untitled (loops every 13 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (11 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (loops every 27 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 15 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (loops every 20 seconds, 33)"},
        {0x34, "runners", "The runners"},
        {0x35, "untitled_35", "Untitled (loops every 48 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 29 seconds, 36)"},
        {0x37, "classic_race", "A classic race"},
        {0x38, "title", "Title"},
        {0x39, "untitled_39", "Untitled (loops every 15 seconds, 39)"},
        {0x3A, "ranking", "The horses' times"},
        {0x3B, "untitled_3b", "Untitled (12 seconds, 3B)", true},
        {0x3C, "untitled_3c", "Untitled (16 seconds, 3C)"},
        {0x3D, "finish_order", "Order of finish"},
        {0x3E, "last_straight", "The last straight"},
        {0x3F, "untitled_3f", "Untitled (loops every 40 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (loops every 14 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (loops every 17 seconds, 41)"},
        {0x42, "how_to_play", "How to play"},
        {0x43, "game_over", "Game over", true},
        {0x44, "untitled_44", "Untitled (22 seconds, 44)"},
        {0x45, "horse_select", "Horse select"},
        {0x46, "untitled_46", "Untitled (85 seconds, 46)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
