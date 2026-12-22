// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Mr. Do!: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x23, "untitled_23", "Untitled (loops every 7 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 8 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 56 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 24 seconds, 26)"},
        {0x27, "title", "Title"},
        {0x29, "rounds", "The rounds"},
        {0x2F, "how_to_play", "How to play"},
        {0x39, "untitled_39", "Untitled (loops every 25 seconds, 39)"},
        {0x43, "untitled_43", "Untitled (loops every 33 seconds, 43)"},
        {0x44, "ranking", "Best five"},
        {0x45, "untitled_45", "Untitled (loops every 19 seconds, 45)"},
        {0x46, "game_over", "Game over", true},
        {0x47, "name_entry", "Name entry"},
        {0x48, "untitled_48", "Untitled (loops every 46 seconds, 48)"},
        {0x49, "untitled_49", "Untitled (4 seconds, 49)", true},
        {0x4A, "untitled_4a", "Untitled (4 seconds, 4A)", true},
        {0x4B, "continue", "Continue"},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
