// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Treasure of the Caribbean: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x80, "opponent_2", "Second opponent"},
        {0x81, "opponent_4", "Fourth opponent"},
        {0x84, "title", "Title"},
        {0x85, "opponent_1", "First opponent"},
        {0x86, "untitled_86", "Untitled (4 seconds, 86)", true},
        {0x88, "opponent_3", "Third opponent"},
        {0x89, "opponent_5", "Fifth opponent"},
        {0x8A, "opening", "Opening", true},
        {0x8C, "untitled_8c", "Untitled (loops every 38 seconds, 8C)"},
        {0x8D, "opponent_6", "Sixth opponent"},
        {0x8E, "opponent_7", "Seventh opponent"},
        {0x8F, "boot", "The Neo Geo logo", true},
        {0x92, "untitled_92", "Untitled (loops every 16 seconds, 92)"},
        {0x93, "untitled_93", "Untitled (loops every 16 seconds, 93)"},
        {0x94, "pause", "Pause"},
        {0x95, "untitled_95", "Untitled (4 seconds, 95)", true},
        {0x96, "match_lost", "Match lost", true},
        {0x97, "untitled_97", "Untitled (4 seconds, 97)", true},
        {0x98, "untitled_98", "Untitled (loops every 4 seconds, 98)"},
        {0x99, "untitled_99", "Untitled (4 seconds, 99)", true},
    };
}

} // namespace neogecomp
