// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Samurai Shodown IV: Amakusa's Revenge: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Each is named by the screen or the opponent it is asked for with, seen as the game is played through; one not seen is
// listed as untitled, with its length (timed on the sound program run on its own).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "opening", "Opening", true},
        {0x22, "haohmaru", "Haohmaru"},
        {0x23, "genjuro", "Genjuro"},
        {0x24, "fight_cherry_trees", "Fight (cherry trees)"},
        {0x25, "fight_bamboo_forest", "Fight (bamboo forest)"},
        {0x26, "fight_burning_village", "Fight (burning village)"},
        {0x27, "fight_first_opponent", "Fight (first opponent)"},
        {0x28, "untitled_28", "Untitled (53 seconds)"},
        {0x29, "the_end", "The end", true},
        {0x2C, "before_a_fight", "Before a fight", true},
        {0x2D, "ending", "Ending"},
        {0x2E, "before_amakusa", "Before Amakusa"},
        {0x2F, "untitled_2f", "Untitled (8 seconds)", true},
        {0x30, "fight_burning_village_another", "Fight (burning village, another)"},
        {0x31, "fight_rocks_at_night", "Fight (rocks at night)"},
        {0x32, "amakusa", "Amakusa"},
        {0x33, "zankuro", "Zankuro"},
    };
}

} // namespace neogecomp
