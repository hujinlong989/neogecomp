// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Minna-san no Okagesama Desu: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "nori_chan", "Nori-chan"},
        {0x22, "untitled_22", "Untitled (loops every 27 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 16 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 8 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 7 seconds, 25)"},
        {0x27, "untitled_27", "Untitled (loops every 13 seconds, 27)"},
        {0x28, "untitled_28", "Untitled (4 seconds, 28)", true},
        {0x30, "untitled_30", "Untitled (loops every 13 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 14 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 13 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (8 seconds, 33)", true},
        {0x34, "untitled_34", "Untitled (4 seconds, 34)", true},
        {0x35, "untitled_35", "Untitled (1 seconds, 35)", true},
        {0x36, "untitled_36", "Untitled (loops every 31 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (loops every 33 seconds, 37)"},
        {0x38, "untitled_38", "Untitled (loops every 33 seconds, 38)"},
        {0x40, "opening", "Opening"},
        {0x41, "untitled_41", "Untitled (2 seconds, 41)", true},
        {0x42, "untitled_42", "Untitled (loops every 5 seconds, 42)"},
        {0x43, "untitled_43", "Untitled (loops every 12 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (loops every 26 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (loops every 7 seconds, 45)"},
        {0x46, "opponent_select", "Opponent select"},
        {0x47, "untitled_47", "Untitled (loops every 27 seconds, 47)"},
        {0x48, "untitled_48", "Untitled (loops every 35 seconds, 48)"},
        {0x50, "untitled_50", "Untitled (7 seconds, 50)", true},
        {0x5F, "untitled_5f", "Untitled (7 seconds, 5F)", true},
    };
}

} // namespace neogecomp
