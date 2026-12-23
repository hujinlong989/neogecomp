// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Mahjong Kyo Retsuden: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "untitled_21", "Untitled (loops every 4 seconds, 21)"},
        {0x22, "name", "Name entry"},
        {0x23, "untitled_23", "Untitled (7 seconds, 23)", true},
        {0x24, "untitled_24", "Untitled (3 seconds, 24)", true},
        {0x25, "untitled_25", "Untitled (loops every 7 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 66 seconds, 26)"},
        {0x27, "untitled_27", "Untitled (loops every 66 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (loops every 72 seconds, 28)"},
        {0x29, "untitled_29", "Untitled (loops every 72 seconds, 29)"},
        {0x2A, "untitled_2a", "Untitled (loops every 22 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 22 seconds, 2B)"},
        {0x2C, "opening", "Opening"},
        {0x40, "untitled_40", "Untitled (loops every 80 seconds, 40)"},
        {0x41, "untitled_41", "Untitled (loops every 80 seconds, 41)"},
        {0x46, "untitled_46", "Untitled (loops every 125 seconds, 46)"},
        {0x47, "untitled_47", "Untitled (loops every 63 seconds, 47)"},
        {0x4D, "untitled_4d", "Untitled (142 seconds, 4D)"},
        {0x4F, "untitled_4f", "Untitled (14 seconds, 4F)"},
        {0x50, "untitled_50", "Untitled (loops every 75 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (129 seconds, 51)"},
        {0x52, "untitled_52", "Untitled (73 seconds, 52)"},
        {0x53, "untitled_53", "Untitled (160 seconds, 53)"},
        {0x54, "untitled_54", "Untitled (89 seconds, 54)"},
        {0x55, "how_to_play", "How to play"},
        {0x56, "untitled_56", "Untitled (17 seconds, 56)"},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
