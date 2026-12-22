// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// NAM-1975: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x22, "untitled_22", "Untitled (loops every 64 seconds, 22)"},
        {0x23, "untitled_23", "Untitled (loops every 35 seconds, 23)"},
        {0x24, "untitled_24", "Untitled (loops every 64 seconds, 24)"},
        {0x25, "untitled_25", "Untitled (loops every 32 seconds, 25)"},
        {0x26, "untitled_26", "Untitled (loops every 32 seconds, 26)"},
        {0x27, "scene_1", "Scene 1"},
        {0x28, "untitled_28", "Untitled (loops every 15 seconds, 28)"},
        {0x29, "boss", "Bosses"},
        {0x2A, "scene_9_2", "Scene 9"},
        {0x2B, "untitled_2b", "Untitled (loops every 37 seconds, 2B)"},
        {0x2C, "scene_13", "Scene 13"},
        {0x2D, "untitled_2d", "Untitled (loops every 37 seconds, 2D)"},
        {0x2F, "scene_18", "Scene 18"},
        {0x30, "opening", "Opening"},
        {0x31, "story", "The story and How to play"},
        {0x33, "scene_9_1", "Scene 9, opening", true},
        {0x35, "scene_5", "Scene 5"},
        {0x36, "untitled_36", "Untitled (loops every 48 seconds, 36)"},
        {0x37, "untitled_37", "Untitled (4 seconds, 37)", true},
        {0x38, "untitled_38", "Untitled (loops every 27 seconds, 38)"},
        {0x39, "between", "Between scenes"},
        {0x3A, "scene_17", "Scene 17"},
        {0x3E, "untitled_3e", "Untitled (17 seconds, 3E)"},
        {0x3F, "untitled_3f", "Untitled (44 seconds, 3F)"},
    };
}

} // namespace neogecomp
