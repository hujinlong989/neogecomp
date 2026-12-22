// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pop'n Bounce: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x20, "untitled_20", "Untitled (loops every 69 seconds, 20)"},
        {0x21, "title", "Title"},
        {0x22, "stages_13", "Stages 13 to 16"},
        {0x23, "stages_1", "Stages 1 to 4"},
        {0x24, "stages_5", "Stages 5 to 8"},
        {0x25, "stages_9", "Stages 9 to 12"},
        {0x26, "untitled_26", "Untitled (loops every 17 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (over a minute, 27)"},
        {0x28, "untitled_28", "Untitled (over a minute, 28)"},
        {0x29, "untitled_29", "Untitled (over a minute, 29)"},
        {0x2A, "untitled_2a", "Untitled (over a minute, 2A)"},
        {0x2B, "untitled_2b", "Untitled (over a minute, 2B)"},
        {0x2C, "versus", "Vs. match"},
        {0x2D, "select", "Select"},
        {0x2E, "how_to_play", "How to play"},
    };
}

} // namespace neogecomp
