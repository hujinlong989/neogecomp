// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Samurai Shodown III: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Each is named by the character whose stage it plays on, or by the screen, seen as the game is played; one not seen is
// listed as untitled, with its length (timed on the sound program run on its own).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "haohmaru", "Haohmaru"},
        {0x22, "ukyo", "Ukyo"},
        {0x23, "galford", "Galford"},
        {0x24, "nakoruru", "Nakoruru"},
        {0x25, "genjuro", "Genjuro"},
        {0x26, "kyoshiro", "Kyoshiro"},
        {0x27, "hanzo", "Hanzo"},
        {0x28, "basara", "Basara"},
        {0x29, "gaira", "Gaira"},
        {0x2A, "shizumaru", "Shizumaru"},
        {0x2B, "rimururu", "Rimururu"},
        {0x2C, "untitled_2c", "Untitled (87 seconds, looped)"},
        {0x2D, "amakusa", "Amakusa"},
        {0x2E, "zankuro", "Zankuro"},
        {0x2F, "zankuro_another", "Zankuro (another)"},
        {0x30, "character_select", "Character select"},
        {0x31, "before_a_fight", "Before a fight", true},
        {0x32, "after_a_fight", "After a fight", true},
        {0x33, "continue", "Continue", true},
        {0x34, "untitled_34", "Untitled (8 seconds)", true},
        {0x35, "untitled_35", "Untitled (22 seconds)", true},
        {0x36, "untitled_36", "Untitled (35 seconds)", true},
        {0x37, "untitled_37", "Untitled (34 seconds)", true},
        {0x38, "untitled_38", "Untitled (4 seconds)", true},
        {0x39, "after_a_fight_another", "After a fight (another)", true},
        {0x3A, "before_zankuro", "Before Zankuro", true},
        {0x3B, "untitled_3b", "Untitled (over two minutes)"},
        {0x3C, "opening", "Opening", true},
        {0x3D, "untitled_3d", "Untitled (2 seconds)", true},
        {0x3E, "game_over", "Game over", true},
        {0x3F, "untitled_3f", "Untitled (half a second)", true},
        {0x40, "untitled_40", "Untitled (81 seconds)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds)", true},
    };
}

} // namespace neogecomp
