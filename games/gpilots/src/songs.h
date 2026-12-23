// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ghost Pilots: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (5 seconds, 21)", true},
        {0x22, "how_to_play", "How to play"},
        {0x23, "mission_1", "Mission 1"},
        {0x24, "mission_4", "Mission 4"},
        {0x25, "mission_7", "Missions 7 and 10"},
        {0x26, "mission_8", "Missions 8 and 11"},
        {0x29, "mission_9", "Missions 9 and 12"},
        {0x2A, "mission_2", "Missions 2 and 5"},
        {0x2B, "mission_3", "Missions 3 and 6"},
        {0x2E, "boss_1", "Boss of mission 1"},
        {0x2F, "boss_12", "Last boss"},
        {0x30, "boss_7", "Bosses of missions 7 to 11"},
        {0x31, "boss_2", "Bosses of missions 2 to 6"},
        {0x32, "lost", "Mission lost", true},
        {0x33, "untitled_33", "Untitled (5 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (loops every 16 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 16 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (13 seconds, 36)", true},
        {0x37, "untitled_37", "Untitled (10 seconds, 37)", true},
        {0x38, "opening", "Opening", true},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
