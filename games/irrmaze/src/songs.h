// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Irritating Maze: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "novice", "Novice and beginner"},
        {0x22, "hurry_up", "Hurry up"},
        {0x23, "expert", "Expert"},
        {0x24, "professional_1", "Professional 1"},
        {0x25, "professional_2", "Professional 2"},
        {0x26, "practice", "Practice"},
        {0x27, "game_over", "Game over", true},
        {0x28, "name", "Name entry"},
        {0x29, "course", "Course introduction"},
        {0x2B, "ranking", "Ranking"},
        {0x2D, "ending", "Ending"},
        {0x2E, "title", "Title"},
        {0x2F, "borot", "Borot the robot", true},
        {0x30, "goal", "Goal", true},
        {0x31, "record", "A record", true},
        {0x34, "untitled_34", "Untitled (loops every 9 seconds, 34)"},
    };
}

} // namespace neogecomp
