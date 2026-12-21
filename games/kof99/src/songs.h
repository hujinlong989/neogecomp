// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters '99: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Titles are VGMRips' for the game's music. Each number was matched to its title by its length (the sound program run on
// its own, the song's intro and loop timed: tools/song_time.py) and by the screens it is asked for in, the game played
// from the title to the credits. VGMRips' Standby is 39 and 38, one after the other. 3D, 3E and 3F are on no list: they
// are named for where they play. The game's own table (0B1B5C) gives 45 for 21 and 46 for 43, so those two are never
// heard. 2F and 47 to 56 play nothing.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "burning_dna_early", "Burning D.N.A. (Early version of the title's, not used)", true},
        {0x22, "kd_0079", "KD-0079 (Hero Team)"},
        {0x23, "176th_street", "176th Street (Fatal Fury Team)"},
        {0x24, "ryu_ko", "Ryu-Ko (Art of Fighting Team)"},
        {0x25, "w_w_iii", "W.W. III (Ikari Team)"},
        {0x26, "psycho_sonic_trip", "Psycho Sonic Trip ~Dance at the Paddy Field~ (Psycho Soldier Team)"},
        {0x27, "sha_la_la", "Sha-La-La (Women Fighters Team)"},
        {0x28, "the_way_to_rebirth", "The Way to Rebirth (Korea Team)"},
        {0x29, "mechanical_bless", "Mechanical Bless (Midboss Stage)"},
        {0x2A, "dear_falling_angel", "Dear Falling Angel (Boss Stage)"},
        {0x2B, "cross_fire", "Cross Fire (Credits)"},
        {0x2C, "tears", "Tears (Kyo Kusanagi)"},
        {0x2D, "sadistic_eyes", "Sadistic Eyes (Iori Yagami)"},
        {0x2E, "esaka_acid_mix", "Esaka? (Acid Mix) (Kyo-1 and Kyo-2)"},
        {0x30, "dangerous_toys", "Dangerous Toys (Intermission)"},
        {0x31, "final_battle", "Final Battle? (Midboss Appearance Demo)"},
        {0x32, "hello_goodbye", "Hello, Goodbye (Boss Appearance Demo)"},
        {0x33, "escape_from_the_base", "Escape from the Base-70599 (Boss Defeated Demo 1)"},
        {0x34, "mysterious_drop", "Mysterious Drop (Ending 2)"},
        {0x35, "good_afternoon", "Good Afternoon (Ending 3)"},
        {0x36, "c_c_trick", "C.C. Trick (Ending 4)"},
        {0x37, "without_saying_goodbye", "Without Saying Goodbye (Ending 5)"},
        {0x38, "standby", "Standby (Player Select)"},
        {0x39, "standby_how_to_play", "Standby (How to Play, Order Select)"},
        {0x3A, "the_survivor", "The Survivor (Victory Demo)", true},
        {0x3B, "melting_point", "Melting Point (Continue)", true},
        {0x3C, "will_you_marry_me", "Will You Marry Me? (Ending 6)"},
        {0x3D, "before_final_battle", "Untitled (Midboss Appearance Demo, before Final Battle?)"},
        {0x3E, "after_final_battle", "Untitled (Midboss Appearance Demo, after Final Battle?)"},
        {0x3F, "the_survivor_single", "Untitled (Victory Demo, one-on-one match)", true},
        {0x40, "name_entry", "Escape from the Base-70599 (Name Entry)"},
        {0x41, "collapse", "Collapse (Boss Defeated Demo 2)"},
        {0x42, "meet_again", "Meet Again (Kyo or Iori Appears)"},
        {0x43, "burning_dna_beta_early", "Burning D.N.A. Beta (Early version, not used)"},
        {0x44, "silver_lining", "Silver Lining (Ending 1)"},
        {0x45, "burning_dna", "Burning D.N.A. (Title)", true},
        {0x46, "burning_dna_beta", "Burning D.N.A. Beta (Arcade title, credit in)"},
    };
}

} // namespace neogecomp
