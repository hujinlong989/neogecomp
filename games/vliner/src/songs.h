// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// V-Liner: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (2 seconds, 21)", true},
        {0x22, "coin", "A coin goes in", true},
        {0x23, "bet", "A bet", true},
        {0x24, "reels", "The reels turn"},
        {0x25, "untitled_25", "Untitled (1 seconds, 25)", true},
        {0x26, "untitled_26", "Untitled (2 seconds, 26)", true},
        {0x27, "untitled_27", "Untitled (1 seconds, 27)", true},
        {0x28, "untitled_28", "Untitled (1 seconds, 28)", true},
        {0x29, "untitled_29", "Untitled (2 seconds, 29)", true},
        {0x2A, "untitled_2a", "Untitled (4 seconds, 2A)", true},
        {0x2B, "untitled_2b", "Untitled (1 seconds, 2B)", true},
        {0x2C, "untitled_2c", "Untitled (1 seconds, 2C)", true},
        {0x2D, "untitled_2d", "Untitled (loops every 2 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (2 seconds, 2E)", true},
        {0x2F, "untitled_2f", "Untitled (2 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (1 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (loops every 3 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (1 seconds, 32)", true},
        {0x33, "untitled_33", "Untitled (loops every 3 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 3 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 2 seconds, 35)"},
        {0x42, "untitled_42", "Untitled (1 seconds, 42)", true},
        {0x43, "untitled_43", "Untitled (1 seconds, 43)", true},
        {0x44, "untitled_44", "Untitled (loops every 2 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (1 seconds, 45)", true},
        {0x46, "untitled_46", "Untitled (2 seconds, 46)", true},
        {0x47, "untitled_47", "Untitled (1 seconds, 47)", true},
        {0x48, "untitled_48", "Untitled (1 seconds, 48)", true},
        {0x49, "untitled_49", "Untitled (2 seconds, 49)", true},
        {0x4A, "untitled_4a", "Untitled (4 seconds, 4A)", true},
        {0x4B, "untitled_4b", "Untitled (1 seconds, 4B)", true},
        {0x4C, "untitled_4c", "Untitled (1 seconds, 4C)", true},
        {0x4D, "untitled_4d", "Untitled (loops every 2 seconds, 4D)"},
        {0x4E, "untitled_4e", "Untitled (2 seconds, 4E)", true},
        {0x4F, "untitled_4f", "Untitled (2 seconds, 4F)", true},
        {0x50, "untitled_50", "Untitled (1 seconds, 50)", true},
        {0x51, "untitled_51", "Untitled (loops every 8 seconds, 51)"},
        {0x52, "untitled_52", "Untitled (1 seconds, 52)", true},
        {0x53, "untitled_53", "Untitled (loops every 3 seconds, 53)"},
        {0x54, "untitled_54", "Untitled (loops every 3 seconds, 54)"},
        {0x55, "untitled_55", "Untitled (loops every 2 seconds, 55)"},
    };
}

} // namespace neogecomp
