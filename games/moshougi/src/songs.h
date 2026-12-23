// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Shougi no Tatsujin: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "match", "A match"},
        {0x05, "untitled_05", "Untitled (loops every 75 seconds, 05)"},
        {0x06, "untitled_06", "Untitled (loops every 71 seconds, 06)"},
        {0x07, "untitled_07", "Untitled (loops every 96 seconds, 07)"},
        {0x08, "mode_select", "Mode select"},
        {0x09, "untitled_09", "Untitled (7 seconds, 09)", true},
        {0x0A, "untitled_0a", "Untitled (loops every 77 seconds, 0A)"},
        {0x0B, "untitled_0b", "Untitled (7 seconds, 0B)", true},
        {0x30, "opening", "Opening"},
    };
}

} // namespace neogecomp
