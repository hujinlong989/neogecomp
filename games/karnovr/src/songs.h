// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Karnov's Revenge: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Each is named by the screen or stage it is asked for in, seen as the game is played; the endings not seen go by the
// fighters' order, which the stages' songs keep. A stage has two: the second as a fighter's life runs low.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x02, "title", "Title", true},
        {0x03, "player_select", "Player select"},
        {0x04, "winner", "Winner", true},
        {0x05, "untitled_05", "Untitled (24 seconds)"},
        {0x06, "untitled_06", "Untitled (2 seconds)", true},
        {0x07, "untitled_07", "Untitled (another, 2 seconds)", true},
        {0x09, "bonus_stage_ox", "Bonus stage (Ox)"},
        {0x0A, "ray_stage", "Ray stage"},
        {0x0B, "feilin_stage", "Feilin stage"},
        {0x0C, "ryoko_stage", "Ryoko stage"},
        {0x0D, "matlok_stage", "Matlok stage"},
        {0x0E, "samchay_stage", "Samchay stage"},
        {0x0F, "lee_stage", "Lee stage"},
        {0x10, "mizoguchi_stage", "Mizoguchi stage"},
        {0x11, "jean_stage", "Jean stage"},
        {0x12, "marstorius_stage", "Marstorius stage"},
        {0x13, "yungmie_stage", "Yungmie stage"},
        {0x14, "zazie_stage", "Zazie stage"},
        {0x15, "clown_stage", "Clown stage"},
        {0x16, "karnov_stage", "Karnov stage"},
        {0x17, "ray_stage_life_low", "Ray stage, life low"},
        {0x18, "feilin_stage_life_low", "Feilin stage, life low"},
        {0x19, "ryoko_stage_life_low", "Ryoko stage, life low"},
        {0x1A, "matlok_stage_life_low", "Matlok stage, life low"},
        {0x1B, "samchay_stage_life_low", "Samchay stage, life low"},
        {0x1C, "lee_stage_life_low", "Lee stage, life low"},
        {0x1D, "mizoguchi_stage_life_low", "Mizoguchi stage, life low"},
        {0x1E, "jean_stage_life_low", "Jean stage, life low"},
        {0x1F, "marstorius_stage_life_low", "Marstorius stage, life low"},
        {0x20, "yungmie_stage_life_low", "Yungmie stage, life low"},
        {0x21, "zazie_stage_life_low", "Zazie stage, life low"},
        {0x22, "clown_stage_life_low", "Clown stage, life low"},
        {0x23, "karnov_stage_life_low", "Karnov stage, life low"},
        {0x24, "ray_ending", "Ray ending"},
        {0x25, "feilin_ending", "Feilin ending"},
        {0x26, "ryoko_ending", "Ryoko ending"},
        {0x27, "matlok_ending", "Matlok ending"},
        {0x28, "samchay_ending", "Samchay ending"},
        {0x29, "lee_ending", "Lee ending"},
        {0x2A, "mizoguchi_ending", "Mizoguchi ending"},
        {0x2B, "jean_ending", "Jean ending"},
        {0x2C, "marstorius_ending", "Marstorius ending"},
        {0x2D, "yungmie_ending", "Yungmie ending"},
        {0x2E, "zazie_ending", "Zazie ending"},
        {0x2F, "clown_ending", "Clown ending"},
        {0x30, "karnov_ending", "Karnov ending"},
        {0x31, "untitled_31", "Untitled (another still, 2 seconds)", true},
        {0x32, "opening", "Opening", true},
    };
}

} // namespace neogecomp
