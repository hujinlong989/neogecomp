// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Bang Bead: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order. Each is
// named for where the game asks for it (playing it with the sound commands logged). One whose place is not known is
// listed as untitled, with its length.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x21, "opening", "Opening"},
        {0x22, "opening_2", "Opening, the second time round"},
        {0x23, "how_to_play", "How to play"},
        {0x24, "player_select", "Player select"},
        {0x25, "untitled_25", "Untitled (loops every 40 seconds, 25)"},
        {0x26, "opponent_1_round_2", "Opponent 1: round 2"},
        {0x27, "opponent_1_round_1", "Opponent 1: round 1"},
        {0x28, "untitled_28", "Untitled (loops every 20 seconds, 28)"},
        {0x29, "opponents_2_3_round_2", "Opponents 2 and 3: round 2"},
        {0x2A, "opponents_2_3_round_1", "Opponents 2 and 3: round 1"},
        {0x2B, "untitled_2b", "Untitled (loops every 20 seconds, 2B)"},
        {0x2C, "opponents_4_5_round_2", "Opponents 4 and 5: round 2"},
        {0x2D, "opponents_4_5_round_1", "Opponents 4 and 5: round 1"},
        {0x2E, "untitled_2e", "Untitled (loops every 22 seconds, 2E)"},
        {0x2F, "opponents_6_7_round_2", "Opponents 6 and 7: round 2"},
        {0x30, "opponents_6_7_round_1", "Opponents 6 and 7: round 1"},
        {0x31, "untitled_31", "Untitled (loops every 30 seconds, 31)"},
        {0x32, "untitled_32", "Untitled (loops every 16 seconds, 32)"},
        {0x33, "match_lost", "Match lost", true},
        {0x34, "untitled_34", "Untitled (loops every 38 seconds, 34)"},
        {0x35, "untitled_35", "Untitled (loops every 24 seconds, 35)"},
        {0x36, "untitled_36", "Untitled (2 seconds, 36)", true},
        {0x37, "untitled_37", "Untitled (5 seconds, 37)", true},
        {0x38, "round_lost", "Round lost", true},
        {0x39, "untitled_39", "Untitled (3 seconds, 39)", true},
        {0x3A, "untitled_3a", "Untitled (4 seconds, 3A)", true},
        {0x3B, "versus", "Versus", true},
        {0x5F, "logo", "Neo Geo logo", true},
    };
}

} // namespace neogecomp
