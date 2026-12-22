// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// World Heroes 2: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "kim_dragon", "Kim Dragon"},
        {0x05, "untitled_05", "Untitled (23 seconds, 05)"},
        {0x06, "untitled_06", "Untitled (38 seconds, 06)"},
        {0x07, "untitled_07", "Untitled (5 seconds, 07)", true},
        {0x08, "versus", "Versus"},
        {0x09, "untitled_09", "Untitled (6 seconds, 09)", true},
        {0x0A, "select", "Player select"},
        {0x0B, "untitled_0b", "Untitled (3 seconds, 0B)", true},
        {0x0C, "globe", "The flight to the next battle"},
        {0x0D, "untitled_0d", "Untitled (loops every 18 seconds, 0D)"},
        {0x0E, "untitled_0e", "Untitled (loops every 11 seconds, 0E)"},
        {0x0F, "mudman", "Mudman"},
        {0x11, "muscle_power", "Muscle Power"},
        {0x12, "untitled_12", "Untitled (loops every 40 seconds, 12)"},
        {0x13, "untitled_13", "Untitled (loops every 62 seconds, 13)"},
        {0x14, "rasputin", "Rasputin"},
        {0x16, "untitled_16", "Untitled (loops every 109 seconds, 16)"},
        {0x18, "hanzou", "Hanzou"},
        {0x19, "untitled_19", "Untitled (21 seconds, 19)"},
        {0x1A, "untitled_1a", "Untitled (150 seconds, 1A)"},
        {0x1B, "untitled_1b", "Untitled (loops every 40 seconds, 1B)"},
        {0x1C, "untitled_1c", "Untitled (38 seconds, 1C)"},
        {0x1D, "untitled_1d", "Untitled (loops every 33 seconds, 1D)"},
        {0x1E, "untitled_1e", "Untitled (6 seconds, 1E)", true},
        {0x1F, "untitled_1f", "Untitled (0 seconds, 1F)", true},
        {0x20, "shura", "Shura"},
        {0x21, "janne", "Janne"},
        {0x22, "j_carn", "J. Carn"},
        {0x26, "erick", "Erick"},
        {0x27, "ryoko", "Ryoko"},
        {0x28, "untitled_28", "Untitled (loops every 5 seconds, 28)"},
        {0x29, "fuuma", "Fuuma"},
        {0x2A, "untitled_2a", "Untitled (loops every 174 seconds, 2A)"},
        {0x2B, "untitled_2b", "Untitled (loops every 23 seconds, 2B)"},
        {0x2C, "untitled_2c", "Untitled (52 seconds, 2C)"},
        {0x2D, "untitled_2d", "Untitled (loops every 24 seconds, 2D)"},
        {0x2E, "untitled_2e", "Untitled (loops every 24 seconds, 2E)"},
        {0x2F, "captain_kidd", "Captain Kidd"},
        {0x30, "untitled_30", "Untitled (loops every 35 seconds, 30)"},
        {0x31, "untitled_31", "Untitled (loops every 58 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 53 seconds, 32)"},
        {0x33, "untitled_33", "Untitled (23 seconds, 33)"},
        {0x34, "untitled_34", "Untitled (loops every 31 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 85 seconds, 35)"},
        {0x38, "untitled_38", "Untitled (over a minute, 38)"},
        {0x39, "untitled_39", "Untitled (0 seconds, 39)", true},
        {0x3A, "untitled_3a", "Untitled (over a minute, 3A)"},
        {0x3C, "untitled_3c", "Untitled (loops every 2 seconds, 3C)"},
        {0x3E, "untitled_3e", "Untitled (loops every 109 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (108 seconds, 3F)"},
        {0x40, "untitled_40", "Untitled (loops every 58 seconds, 40)"},
        {0x42, "untitled_42", "Untitled (loops every 23 seconds, 42)"},
        {0x43, "untitled_43", "Untitled (loops every 49 seconds, 43)"},
        {0x44, "untitled_44", "Untitled (52 seconds, 44)"},
        {0x45, "untitled_45", "Untitled (27 seconds, 45)"},
        {0x46, "untitled_46", "Untitled (loops every 24 seconds, 46)"},
        {0x47, "untitled_47", "Untitled (loops every 72 seconds, 47)"},
        {0x48, "untitled_48", "Untitled (loops every 48 seconds, 48)"},
        {0x49, "untitled_49", "Untitled (loops every 4 seconds, 49)"},
        {0x4A, "untitled_4a", "Untitled (loops every 60 seconds, 4A)"},
        {0x4B, "untitled_4b", "Untitled (21 seconds, 4B)"},
        {0x4C, "untitled_4c", "Untitled (loops every 35 seconds, 4C)"},
        {0x4D, "untitled_4d", "Untitled (74 seconds, 4D)"},
        {0x4E, "johnny_maximum", "Johnny Maximum"},
        {0x4F, "brocken", "Brocken"},
        {0x50, "untitled_50", "Untitled (loops every 53 seconds, 50)"},
        {0x51, "untitled_51", "Untitled (24 seconds, 51)"},
        {0x52, "untitled_52", "Untitled (23 seconds, 52)"},
    };
}

} // namespace neogecomp
