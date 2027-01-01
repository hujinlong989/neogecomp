// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Project Z: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order, by the game's own names.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x10, "neon_overdrive", "Neon Overdrive (title)"},
        {0x11, "celestial_duel", "Celestial Duel (stage 1)"},
        {0x12, "rise", "Rise (intro)"},
        {0x13, "galactic_breakthrough", "Galactic Breakthrough (stage 4)"},
        {0x14, "final_circuit", "Final Circuit (stage 2)"},
        {0x15, "sector_7", "Sector 7 (stage 3)"},
        {0x16, "celestial_duel_v1", "Celestial Duel V1 (stage 5)"},
        {0x17, "rapid_fire_motif", "Rapid Fire Motif (Zero Hour)"},
        {0x18, "final_boss_protocol", "Final Boss Protocol (bosses)"},
    };
}

} // namespace neogecomp
