// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Kabuki Klash: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "opening", "Opening"},
        {0x22, "manjimaru", "Manjimaru"},
        {0x23, "gokuraku", "Gokuraku"},
        {0x24, "kabuki", "Kabuki"},
        {0x25, "ziria", "Ziria"},
        {0x26, "orochimaru", "Orochimaru"},
        {0x27, "kinu", "Kinu"},
        {0x28, "tsunade", "Tsunade"},
        {0x29, "yagumo", "Yagumo"},
        {0x2A, "untitled_2a", "Untitled (loops every 118 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 57 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (loops every 73 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 52 seconds, 2D)"},
        {0x2E, "select", "Player select"},
        {0x2F, "untitled_2f", "Untitled (8 seconds, 2F)", true},
        {0x30, "untitled_30", "Untitled (5 seconds, 30)", true},
        {0x31, "untitled_31", "Untitled (5 seconds, 31)", true},
        {0x32, "untitled_32", "Untitled (5 seconds, 32)", true},
        {0x33, "untitled_33", "Untitled (4 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (4 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (loops every 24 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (loops every 19 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (5 seconds, 37)", true},
        {0x38, "untitled_38", "Untitled (5 seconds, 38)", true},
        {0x39, "untitled_39", "Untitled (162 seconds, 39)"},
        {0x3A, "untitled_3a", "Untitled (loops every 17 seconds, 3A)"},
        {0x3B, "untitled_3b", "Untitled (loops every 26 seconds, 3B)"},
        {0x3C, "untitled_3c", "Untitled (loops every 11 seconds, 3C)"},
        {0x3D, "untitled_3d", "Untitled (loops every 17 seconds, 3D)"},
        {0x3E, "untitled_3e", "Untitled (loops every 10 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (loops every 11 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (loops every 15 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (loops every 10 seconds, 41)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
