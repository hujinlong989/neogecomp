// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Blue's Journey: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "scenes_1_2", "Scenes 1 and 2"},
        {0x05, "scenes_11_14", "Scenes 11 to 14"},
        {0x06, "untitled_06", "Untitled (28 seconds, 06)"},
        {0x07, "scenes_3_6", "Scenes 3 to 6"},
        {0x08, "scenes_15_18", "Scenes 15 to 18"},
        {0x09, "untitled_09", "Untitled (41 seconds, 09)"},
        {0x0A, "untitled_0a", "Untitled (loops every 82 seconds, 0A)"},
        {0x0B, "untitled_0b", "Untitled (loops every 6 seconds, 0B)"},
        {0x0C, "scenes_19_22", "Scenes 19 to 22"},
        {0x0D, "untitled_0d", "Untitled (loops every 5 seconds, 0D)"},
        {0x0E, "untitled_0e", "Untitled (loops every 6 seconds, 0E)"},
        {0x0F, "opening", "Opening"},
        {0x10, "untitled_10", "Untitled (18 seconds, 10)"},
        {0x11, "scenes_7_10", "Scenes 7 to 10"},
        {0x12, "untitled_12", "Untitled (2 seconds, 12)", true},
        {0x13, "untitled_13", "Untitled (5 seconds, 13)", true},
        {0x14, "untitled_14", "Untitled (12 seconds, 14)", true},
        {0x15, "untitled_15", "Untitled (7 seconds, 15)", true},
        {0x16, "untitled_16", "Untitled (loops every 54 seconds, 16)"},
        {0x17, "untitled_17", "Untitled (132 seconds, 17)"},
        {0x18, "untitled_18", "Untitled (1 seconds, 18)", true},
        {0x19, "untitled_19", "Untitled (7 seconds, 19)", true},
        {0x1A, "untitled_1a", "Untitled (loops every 9 seconds, 1A)"},
        {0x1B, "untitled_1b", "Untitled (17 seconds, 1B)"},
        {0x1C, "untitled_1c", "Untitled (5 seconds, 1C)", true},
        {0x1D, "untitled_1d", "Untitled (loops every 16 seconds, 1D)"},
        {0x1E, "untitled_1e", "Untitled (loops every 24 seconds, 1E)"},
        {0x1F, "untitled_1f", "Untitled (loops every 96 seconds, 1F)"},
        {0x20, "untitled_20", "Untitled (over a minute, 20)"},
        {0x21, "untitled_21", "Untitled (loops every 41 seconds, 21)"},
        {0x22, "zone_name", "Zone name"},
        {0x23, "untitled_23", "Untitled (77 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (1 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (1 seconds, 25)", true},
        {0x26, "untitled_26", "Untitled (1 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (3 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (1 seconds, 28)", true},
        {0x29, "untitled_29", "Untitled (1 seconds, 29)", true},
        {0x2A, "untitled_2a", "Untitled (2 seconds, 2A)", true},
        {0x2B, "untitled_2b", "Untitled (1 seconds, 2B)", true},
        {0x2C, "untitled_2c", "Untitled (4 seconds, 2C)", true},
        {0x2D, "untitled_2d", "Untitled (1 seconds, 2D)", true},
        {0x2E, "untitled_2e", "Untitled (1 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (2 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (0 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (0 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (0 seconds, 32)", true},
        {0x33, "untitled_33", "Untitled (0 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (1 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (0 seconds, 35)", true},
        {0x36, "untitled_36", "Untitled (0 seconds, 36)", true},
        {0x37, "untitled_37", "Untitled (0 seconds, 37)", true},
        {0x38, "untitled_38", "Untitled (0 seconds, 38)", true},
        {0x39, "untitled_39", "Untitled (0 seconds, 39)", true},
        {0x3A, "untitled_3a", "Untitled (0 seconds, 3A)", true},
        {0x3B, "untitled_3b", "Untitled (0 seconds, 3B)", true},
        {0x3C, "untitled_3c", "Untitled (0 seconds, 3C)", true},
        {0x3D, "untitled_3d", "Untitled (0 seconds, 3D)", true},
        {0x3E, "untitled_3e", "Untitled (0 seconds, 3E)", true},
        {0x3F, "untitled_3f", "Untitled (0 seconds, 3F)", true},
    };
}

} // namespace neogecomp
