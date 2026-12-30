// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Zintrick: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. 2 songs the cartridge
// repeats are played once on the CD, long enough for a fight or a screen; here they repeat.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Oshidashi Zintrick ~ ZinTricK (Japan) (En,Ja)";
    cd.tracks = {
        {2, 3163440u, 0x5b8d2ba8u},
        {3, 14591220u, 0x6d56c1d1u},
        {4, 14556528u, 0xfa0ad2cfu},
        {5, 617988u, 0x65f8db75u},
        {6, 538608u, 0x098b1c9du},
        {7, 590940u, 0xc70a6ebau},
        {8, 14767032u, 0xb1866609u},
        {9, 14717640u, 0x102a64a8u},
        {10, 2072112u, 0xd21ce010u},
        {11, 8818236u, 0xe856e653u},
        {12, 789096u, 0xe16f1c91u},
        {13, 567420u, 0x71ae3878u},
        {14, 1762824u, 0x57b7ca27u},
        {15, 2049180u, 0x61f2ab2au},
        {16, 1919820u, 0x049de08fu},
        {17, 1839264u, 0xa4e91524u},
        {18, 4210668u, 0xb630eee8u},
        {19, 1986264u, 0x1e125d02u},
        {20, 2528988u, 0x3cee9a05u},
        {21, 1742244u, 0x17247722u},
        {22, 1948632u, 0x9e5ccdb0u},
        {23, 2416680u, 0x1cfdfd9eu},
    };
    cd.songs = {
        {0x04, 3, false},
        {0x05, 2, false},
        {0x06, 4, false},
        {0x07, 11, false},
        {0x08, 15, false},
        {0x09, 16, false},
        {0x0A, 17, false},
        {0x0B, 13, true},
        {0x0C, 8, false},
        {0x0D, 18, false},
        {0x10, 9, false},
        {0x11, 19, false},
        {0x20, 20, false},
        {0x21, 21, false},
        {0x22, 6, true},
        {0x23, 22, false},
        {0x30, 23, false},
        {0x31, 10, false},
        {0x32, 14, false},
        {0x33, 12, false},
        {0x34, 5, true},
        {0x35, 7, true},
    };
    cd.volume = 54;
    return cd;
}

} // namespace neogecomp
