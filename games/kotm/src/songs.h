// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// King of the Monsters: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "match_6_1", "Matches 6 and 12, opening", true},
        {0x22, "match_6_2", "Matches 6 and 12"},
        {0x23, "monsters", "Choosing a mode and a monster"},
        {0x24, "opening", "Title and opening"},
        {0x25, "untitled_25", "Untitled (40 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (12 seconds, 26)", true},
        {0x27, "over", "After a match lost"},
        {0x28, "tokyo_1", "Tokyo (matches 1 and 7), opening", true},
        {0x29, "tokyo_2", "Tokyo (matches 1 and 7)"},
        {0x2B, "match_2_1", "Matches 2 and 8, opening", true},
        {0x2C, "match_2_2", "Matches 2 and 8"},
        {0x2E, "match_3_1", "Matches 3 and 9, opening", true},
        {0x2F, "match_3_2", "Matches 3 and 9"},
        {0x31, "match_4_1", "Matches 4 and 10, opening", true},
        {0x32, "match_4_2", "Matches 4 and 10"},
        {0x34, "match_5_1", "Matches 5 and 11, opening", true},
        {0x35, "match_5_2", "Matches 5 and 11"},
        {0x37, "untitled_37", "Untitled (20 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (28 seconds, 38)"},
        {0x3A, "untitled_3a", "Untitled (38 seconds, 3A)"},
        {0x3C, "untitled_3c", "Untitled (loops every 6 seconds, 3C)"},
    };
}

} // namespace neogecomp
