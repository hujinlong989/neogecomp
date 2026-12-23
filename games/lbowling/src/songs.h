// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// League Bowling: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x22, "mode_select", "Play mode select"},
        {0x23, "title", "Title"},
        {0x25, "untitled_25", "Untitled (loops every 11 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (2 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (loops every 14 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (2 seconds, 28)", true},
        {0x29, "frame", "A frame"},
        {0x2A, "untitled_2a", "Untitled (loops every 27 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 30 seconds, 2B)"},
        {0x2C, "game_over", "Game over", true},
        {0x2D, "untitled_2d", "Untitled (loops every 25 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (3 seconds, 2E)", true},
        {0x2F, "score_sheet", "Score sheet"},
        {0x30, "untitled_30", "Untitled (2 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (2 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (3 seconds, 32)", true},
        {0x33, "untitled_33", "Untitled (2 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (2 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (2 seconds, 35)", true},
        {0x36, "untitled_36", "Untitled (3 seconds, 36)", true},
        {0x37, "untitled_37", "Untitled (2 seconds, 37)", true},
        {0x44, "lets_bowl", "Let's bowl", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
