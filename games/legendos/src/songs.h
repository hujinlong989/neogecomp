// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Legend of Success Joe: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "chapters_2_8", "Chapters 2 and 8", true},
        {0x21, "untitled_21", "Untitled (7 seconds, 21)", true},
        {0x22, "chapters_1_9", "Chapters 1 and 9", true},
        {0x23, "untitled_23", "Untitled (7 seconds, 23)", true},
        {0x24, "untitled_24", "Untitled (7 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (7 seconds, 25)", true},
        {0x26, "untitled_26", "Untitled (7 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (7 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (7 seconds, 28)", true},
        {0x29, "chapters_4_10", "Chapters 4 and 10", true},
        {0x30, "chapters_3_7", "Chapters 3 and 7", true},
        {0x31, "untitled_31", "Untitled (7 seconds, 31)", true},
        {0x32, "opening", "Opening", true},
        {0x33, "chapter_5", "Chapter 5", true},
        {0x34, "chapter_6", "Chapter 6", true},
        {0x35, "untitled_35", "Untitled (7 seconds, 35)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
