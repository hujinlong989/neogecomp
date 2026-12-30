// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// X-99 GP: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is named for where
// the game asks for it (playing it with the sound commands logged).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "track_1", "Track 1"},
        {0x21, "track_2", "Track 2"},
        {0x22, "title", "Title and ship select"},
        {0x23, "track_3", "Track 3"},
    };
}

} // namespace neogecomp
