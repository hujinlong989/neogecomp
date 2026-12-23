// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aggressors of Dark Kombat: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "night_street", "The night street"},
        {0x05, "untitled_05", "Untitled (3 seconds, 05)", true},
        {0x06, "untitled_06", "Untitled (loops every 6 seconds, 06)"},
        {0x07, "untitled_07", "Untitled (10 seconds, 07)", true},
        {0x08, "untitled_08", "Untitled (loops every 46 seconds, 08)"},
        {0x09, "untitled_09", "Untitled (149 seconds, 09)"},
        {0x0A, "car_park", "The car park"},
        {0x0B, "bar_ring", "The ring in the bar"},
        {0x0C, "untitled_0c", "Untitled (loops every 16 seconds, 0C)"},
        {0x0D, "untitled_0d", "Untitled (loops every 8 seconds, 0D)"},
        {0x0E, "untitled_0e", "Untitled (loops every 71 seconds, 0E)"},
        {0x0F, "untitled_0f", "Untitled (loops every 51 seconds, 0F)"},
        {0x10, "untitled_10", "Untitled (4 seconds, 10)", true},
        {0x11, "untitled_11", "Untitled (3 seconds, 11)", true},
        {0x12, "untitled_12", "Untitled (loops every 7 seconds, 12)"},
        {0x13, "select", "Player select"},
        {0x14, "trams", "The tram street"},
        {0x15, "untitled_15", "Untitled (loops every 71 seconds, 15)"},
        {0x16, "untitled_16", "Untitled (36 seconds, 16)"},
        {0x17, "untitled_17", "Untitled (loops every 5 seconds, 17)"},
        {0x18, "untitled_18", "Untitled (2 seconds, 18)", true},
        {0x19, "basketball", "The basketball court"},
        {0x1A, "untitled_1a", "Untitled (loops every 7 seconds, 1A)"},
        {0x1B, "untitled_1b", "Untitled (loops every 32 seconds, 1B)"},
        {0x1C, "untitled_1c", "Untitled (66 seconds, 1C)"},
        {0x1D, "untitled_1d", "Untitled (131 seconds, 1D)"},
        {0x1E, "untitled_1e", "Untitled (loops every 5 seconds, 1E)"},
        {0x1F, "untitled_1f", "Untitled (23 seconds, 1F)"},
        {0x20, "untitled_20", "Untitled (loops every 10 seconds, 20)"},
        {0x21, "untitled_21", "Untitled (loops every 38 seconds, 21)"},
        {0x22, "untitled_22", "Untitled (2 seconds, 22)", true},
        {0x23, "untitled_23", "Untitled (2 seconds, 23)", true},
        {0x24, "untitled_24", "Untitled (loops every 9 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 3 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 10 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (3 seconds, 27)", true},
        {0x2B, "desert", "The desert town"},
        {0x2C, "untitled_2c", "Untitled (loops every 2 seconds, 2C)"},
        {0x2E, "untitled_2e", "Untitled (loops every 76 seconds, 2E)"},
        {0x2F, "untitled_2f", "Untitled (65 seconds, 2F)"},
        {0x30, "untitled_30", "Untitled (97 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (86 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 3 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (4 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (loops every 24 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (3 seconds, 35)", true},
        {0x36, "untitled_36", "Untitled (loops every 16 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (4 seconds, 37)", true},
        {0x38, "untitled_38", "Untitled (2 seconds, 38)", true},
        {0x39, "untitled_39", "Untitled (loops every 10 seconds, 39)"},
        {0x3A, "how_to_play", "How to play"},
        {0x3B, "untitled_3b", "Untitled (loops every 16 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (71 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (18 seconds, 3D)"},
        {0x3E, "waterfall", "The waterfall"},
        {0x3F, "untitled_3f", "Untitled (79 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (154 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (125 seconds, 41)"},
        {0x42, "untitled_42", "Untitled (156 seconds, 42)"},
        {0x43, "forest", "The forest"},
        {0x44, "untitled_44", "Untitled (loops every 71 seconds, 44)"},
        {0x47, "untitled_47", "Untitled (17 seconds, 47)"},
        {0x48, "untitled_48", "Untitled (54 seconds, 48)"},
        {0x4C, "untitled_4c", "Untitled (1 seconds, 4C)", true},
        {0x50, "untitled_50", "Untitled (29 seconds, 50)"},
    };
}

} // namespace neogecomp
