// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Shougi no Tatsujin: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program has four bytes a music command, the track and how it is played
// (80, 84: looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. One song the
// cartridge repeats is played once on the CD, long enough for a fight or a screen; here it repeats.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Shougi no Tatsujin - Master of Syougi (Japan)";
    cd.tracks = {
        {2, 3264576u, 0x4bc80d58u},
        {3, 8406636u, 0x8b55f43bu},
        {4, 21779520u, 0x3614fe35u},
        {5, 21704844u, 0x20393f78u},
        {6, 914340u, 0x20be8d6au},
        {7, 913164u, 0xb81ba27au},
        {8, 3208128u, 0x49c239f4u},
        {9, 21710136u, 0x29036775u},
        {13, 3327492u, 0xd2ee0c6bu},
    };
    cd.songs = {
        {0x04, 4, false},
        {0x05, 9, false},
        {0x06, 8, false},
        {0x07, 13, false},
        {0x08, 3, false},
        {0x09, 6, true},
        {0x0A, 5, false},
        {0x0B, 7, true},
        {0x30, 2, false},
    };
    cd.volume = 57;
    return cd;
}

} // namespace neogecomp
