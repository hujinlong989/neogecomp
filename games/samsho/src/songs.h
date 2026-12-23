// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Samurai Shodown: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Each is named by the character whose stage it plays on, or by the screen, seen as the game is played; one not seen is
// listed as untitled, with its length (timed on the sound program run on its own).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "haohmaru", "Haohmaru"},
        {0x22, "ukyo", "Ukyo"},
        {0x23, "gen_an", "Gen-an"},
        {0x24, "jubei", "Jubei"},
        {0x25, "wan_fu", "Wan-Fu"},
        {0x26, "amakusa_another", "Amakusa (another)"},
        {0x27, "opening", "Opening", true},
        {0x28, "earthquake", "Earthquake"},
        {0x29, "untitled_29", "Untitled (35 seconds, looped)"},
        {0x2A, "amakusa", "Amakusa"},
        {0x2C, "after_a_fight", "After a fight", true},
        {0x2D, "character_select", "Character select"},
        {0x2F, "untitled_2f", "Untitled (12 seconds)", true},
        {0x31, "before_a_fight", "Before a fight", true},
        {0x35, "title_screen", "Title screen", true},
        {0x40, "galford", "Galford"},
        {0x41, "hanzo", "Hanzo"},
        {0x42, "nakoruru", "Nakoruru"},
        {0x43, "tam_tam", "Tam Tam"},
        {0x44, "kyoshiro", "Kyoshiro"},
        {0x45, "charlotte", "Charlotte"},
        {0x46, "untitled_46", "Untitled (50 seconds)", true},
        {0x50, "untitled_50", "Untitled (75 seconds, looped)"},
        {0x51, "untitled_51", "Untitled (19 seconds)", true},
        {0x52, "untitled_52", "Untitled (over two minutes)"},
        {0x53, "continue", "Continue", true},
        {0x54, "game_over", "Game over", true},
        {0x55, "untitled_55", "Untitled (11 seconds)", true},
        {0x56, "untitled_56", "Untitled (9 seconds)", true},
        {0x57, "untitled_57", "Untitled (29 seconds)", true},
        {0x58, "untitled_58", "Untitled (31 seconds)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds)", true},
    };
}

} // namespace neogecomp
