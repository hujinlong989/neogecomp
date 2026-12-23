// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ghostlop: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x01, "opening", "Opening"},
        {0x02, "mode_select", "Mode select"},
        {0x03, "story_1", "The story, third match"},
        {0x04, "story_2", "The story, later matches"},
        {0x05, "lulu", "Lulu the exorcist"},
        {0x06, "opponent_1", "First opponent"},
        {0x07, "opponent_2", "Second opponent"},
        {0x08, "opponent_3", "Third opponent"},
        {0x09, "untitled_09", "Untitled (loops every 42 seconds, 09)"},
        {0x0A, "untitled_0a", "Untitled (loops every 34 seconds, 0A)"},
        {0x0B, "untitled_0b", "Untitled (loops every 50 seconds, 0B)"},
        {0x0C, "opponent_4", "Fourth opponent"},
        {0x0D, "opponent_5", "Fifth opponent"},
        {0x0E, "untitled_0e", "Untitled (loops every 22 seconds, 0E)"},
        {0x0F, "opponent_7", "Seventh opponent"},
        {0x10, "opponent_6", "Sixth opponent"},
        {0x11, "opponent_8", "Last opponent"},
        {0x12, "untitled_12", "Untitled (over a minute, 12)"},
        {0x13, "untitled_13", "Untitled (3 seconds, 13)", true},
        {0x14, "match_over", "Match over", true},
        {0x15, "untitled_15", "Untitled (loops every 6 seconds, 15)"},
        {0x16, "story", "The story"},
        {0x17, "untitled_17", "Untitled (3 seconds, 17)", true},
        {0x18, "continue", "Continue"},
        {0x19, "untitled_19", "Untitled (loops every 48 seconds, 19)"},
        {0x1A, "untitled_1a", "Untitled (7 seconds, 1A)", true},
    };
}

} // namespace neogecomp
