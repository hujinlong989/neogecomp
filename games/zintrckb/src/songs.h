// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Zintrick: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// This prototype's cartridge has no music: its sound program has the numbers and plays nothing for them. Its program still
// asks for them, so a player's own files answer.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "match", "Match"},
        {0x05, "opening", "Opening"},
        {0x06, "untitled_06", "Untitled (06)"},
        {0x07, "menus", "Player and mode select"},
        {0x08, "untitled_08", "Untitled (08)"},
        {0x09, "untitled_09", "Untitled (09)"},
        {0x0A, "untitled_0a", "Untitled (0A)"},
        {0x0B, "game_over", "Game over", true},
        {0x0C, "last_opponent", "Last opponent"},
        {0x0D, "untitled_0d", "Untitled (0D)"},
        {0x10, "untitled_10", "Untitled (10)"},
        {0x11, "untitled_11", "Untitled (11)"},
        {0x20, "untitled_20", "Untitled (20)"},
        {0x21, "untitled_21", "Untitled (21)"},
        {0x22, "match_over", "Match over", true},
        {0x23, "untitled_23", "Untitled (23)"},
        {0x30, "untitled_30", "Untitled (30)"},
        {0x31, "untitled_31", "Untitled (31)"},
        {0x32, "untitled_32", "Untitled (32)"},
        {0x33, "continue", "Continue"},
        {0x34, "versus", "Versus", true},
        {0x35, "untitled_35", "Untitled (35)"},
    };
}

} // namespace neogecomp
