// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Nightmare in the Dark: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (5 seconds, 21)", true},
        {0x22, "untitled_22", "Untitled (loops every 4 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (10 seconds, 23)", true},
        {0x24, "untitled_24", "Untitled (loops every 10 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (3 seconds, 25)", true},
        {0x26, "how_to_play", "How to play", true},
        {0x27, "last_boss", "Last boss"},
        {0x28, "boss", "Boss"},
        {0x29, "opening", "Opening", true},
        {0x2A, "untitled_2a", "Untitled (3 seconds, 2A)", true},
        {0x2B, "stage_begins", "The game begins", true},
        {0x2C, "stage_1", "Stage 1"},
        {0x2D, "stage_2", "Stage 2"},
        {0x2E, "stage_3", "Stage 3"},
        {0x2F, "stage_4", "Stage 4"},
        {0x30, "stage_5", "Stage 5"},
        {0x31, "untitled_31", "Untitled (10 seconds, 31)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
