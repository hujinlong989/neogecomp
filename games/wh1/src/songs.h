// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// World Heroes: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "lantern_gate", "The lantern gate"},
        {0x05, "untitled_05", "Untitled (loops every 30 seconds, 05)"},
        {0x06, "untitled_06", "Untitled (loops every 95 seconds, 06)"},
        {0x07, "untitled_07", "Untitled (loops every 13 seconds, 07)"},
        {0x08, "untitled_08", "Untitled (loops every 7 seconds, 08)"},
        {0x09, "untitled_09", "Untitled (loops every 13 seconds, 09)"},
        {0x0A, "circus", "The circus"},
        {0x0B, "temple", "The temple"},
        {0x0C, "clock_tower", "The clock tower"},
        {0x0D, "untitled_0d", "Untitled (loops every 13 seconds, 0D)"},
        {0x0E, "untitled_0e", "Untitled (loops every 13 seconds, 0E)"},
        {0x0F, "untitled_0f", "Untitled (over a minute, 0F)"},
        {0x10, "tank_hangar", "The tank hangar"},
        {0x11, "mount_fuji", "Mount Fuji"},
        {0x12, "untitled_12", "Untitled (loops every 62 seconds, 12)"},
        {0x13, "untitled_13", "Untitled (108 seconds, 13)"},
        {0x14, "untitled_14", "Untitled (loops every 20 seconds, 14)"},
        {0x15, "untitled_15", "Untitled (loops every 38 seconds, 15)"},
        {0x16, "untitled_16", "Untitled (loops every 69 seconds, 16)"},
        {0x17, "opening", "Opening"},
        {0x18, "untitled_18", "Untitled (6 seconds, 18)", true},
        {0x19, "map", "The map"},
        {0x1A, "untitled_1a", "Untitled (33 seconds, 1A)"},
        {0x1B, "untitled_1b", "Untitled (loops every 7 seconds, 1B)"},
        {0x1C, "untitled_1c", "Untitled (loops every 6 seconds, 1C)"},
        {0x1D, "untitled_1d", "Untitled (31 seconds, 1D)"},
        {0x1E, "untitled_1e", "Untitled (loops every 29 seconds, 1E)"},
        {0x1F, "untitled_1f", "Untitled (loops every 6 seconds, 1F)"},
        {0x20, "untitled_20", "Untitled (loops every 7 seconds, 20)"},
        {0x21, "untitled_21", "Untitled (5 seconds, 21)", true},
        {0x22, "select", "Player select"},
        {0x23, "untitled_23", "Untitled (loops every 50 seconds, 23)"},
    };
}

} // namespace neogecomp
