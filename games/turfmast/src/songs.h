// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Turf Masters: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Titles are VGMRips' for the game's music. Each number was matched to its title by its length (the sound program run on
// its own, the song's intro and loop timed) and by the screens it is asked for in, where those were seen; songs of the
// same length that were not seen go by their order. One nothing settles is listed as untitled.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
#ifdef NEOGECOMP_SONG_21 // (a hack's own)
        {0x21, NEOGECOMP_SONG_21},
#endif
        {0x22, "fujiyama_oriental_golf_club", "Fujiyama Oriental Golf Club - Japan"},
        {0x23, "baden_national_golf_course", "BADEN National Golf Course - Germany"},
        {0x24, "grand_canyon_golf_course_u_s_a", "Grand Canyon Golf Course - U.S.A."},
        {0x25, "blue_lagoon_golf_course", "Blue Lagoon Golf Course - Australia"},
        {0x26, "here_comes_a_new_challenger", "Here Comes a New Challenger", true},
        {0x27, "hole_info", "Hole Info"},
        {0x28, "game_over", "Game Over", true},
        {0x29, "leaderboard", "Leaderboard"},
        {0x2A, "game_character_course", "Game, Character, Course Selection"},
        {0x2B, "game_start", "Game Start", true},
        {0x2C, "a_holes_result", "A hole's result", true},
        {0x2D, "a_holes_result_2d", "A hole's result", true},
        {0x2E, "a_holes_result_2e", "A hole's result", true},
        {0x2F, "hole_in_one_competition_record", "Hole-In-One, Competition Record Update, Closest to the Pin Record Update", true},
        {0x30, "title", "Title", true},
        {0x31, "untitled_31", "Untitled (11 seconds)", true},
        {0x32, "game_explanation_result_screen", "Game Explanation, Result Screen, Staff Roll"},
        {0x33, "nazca_logo", "Nazca Logo", true},
        {0x34, "untitled_34", "Untitled (36 seconds)", true},
        {0x35, "untitled_35", "Untitled (17 seconds)", true},
    };
}

} // namespace neogecomp
