// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Idol Mahjong Final Romance 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// The cartridge has no music. Its program still asks for the CD version's tracks, and these are those tracks' numbers.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {2, "video_system_logo", "Video System logo", true},
        {3, "title", "Title", true},
        {5, "item_shop", "Item shop"},
        {7, "opponent_1", "First opponent"},
        {9, "opponent_2", "Second opponent"},
        {11, "opponent_3", "Third opponent"},
        {13, "opponent_4", "Fourth opponent"},
        {15, "opponent_5", "Fifth opponent"},
        {17, "opponent_6", "Sixth opponent"},
        {19, "opponent_7", "Seventh opponent"},
        {21, "opponent_8", "Eighth opponent"},
        {23, "opponent_9", "Ninth opponent"},
    };
}

} // namespace neogecomp
