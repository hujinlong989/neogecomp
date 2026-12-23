// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Samurai Shodown V: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Each is named by the screen or the opponent it is asked for with, seen as the game is played through; one not seen is
// listed as untitled, with its length (timed on the sound program run on its own).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "opening", "Opening"},
        {0x22, "player_select", "Player select"},
        {0x23, "untitled_23", "Untitled"},
        {0x24, "staff_roll", "Staff roll"},
        {0x25, "untitled_25", "Untitled (5 seconds)", true},
        {0x26, "untitled_26", "Untitled (13 seconds)", true},
        {0x27, "untitled_27", "Untitled (36 seconds)", true},
        {0x28, "untitled_28", "Untitled (4 seconds)", true},
        {0x29, "before_a_fight", "Before a fight", true},
        {0x2A, "winner", "Winner", true},
        {0x2B, "untitled_2b", "Untitled"},
        {0x2C, "untitled_2c", "Untitled (16 seconds)", true},
        {0x2D, "the_end", "The end", true},
        {0x2E, "shuri_castle_mina", "Shuri Castle (Mina)"},
        {0x2F, "untitled_2f", "Untitled (75 seconds)"},
        {0x30, "mountains_yunfei", "Mountains (Yunfei)"},
        {0x31, "hell_kusaregedo", "Hell (Kusaregedo)"},
        {0x32, "ship_at_night_tam_tam", "Ship at night (Tam Tam)"},
        {0x33, "battlefield_yumeji", "Battlefield (Yumeji)"},
        {0x34, "battlefield_at_dusk_gaoh", "Battlefield at dusk (Gaoh)"},
        {0x35, "untitled_35", "Untitled (180 seconds)"},
        {0x3A, "untitled_3a", "Untitled (77 seconds)"},
        {0x40, "waterfall_galford", "Waterfall (Galford)"},
        {0x41, "untitled_41", "Untitled"},
        {0x42, "village_in_the_snow_rimururu", "Village in the snow (Rimururu)"},
        {0x43, "cliffs_by_the_water_sogetsu", "Cliffs by the water (Sogetsu)"},
        {0x44, "theatre_and_cherry_trees", "Theatre (Kyoshiro) and cherry trees (Sankuro)"},
        {0x45, "beach_ukyo", "Beach (Ukyo)"},
        {0x46, "untitled_46", "Untitled (37 seconds)"},
        {0x47, "hold_of_a_ship_basara", "Hold of a ship (Basara)"},
        {0x48, "untitled_48", "Untitled (52 seconds)"},
        {0x49, "stone_steps_gaira", "Stone steps (Gaira)"},
        {0x4A, "untitled_4a", "Untitled (4 seconds)", true},
        {0x4B, "untitled_4b", "Untitled (33 seconds)"},
        {0x4C, "untitled_4c", "Untitled (4 seconds)", true},
    };
}

} // namespace neogecomp
