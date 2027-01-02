// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Commando: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. The CD plays a looped track to its end and starts it again. One goes back to an
// earlier part before the end, to the sample, and loops there (`loops`); the others start again, as on the CD. Tracks
// 7, 9, 12, 13, 23, 24, 26, 28 are the cartridge's own music recorded, so they are left to the board. 6 songs the
// cartridge repeats are played once on the CD, long enough for a fight or a screen; here they repeat.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Ninja Commando (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1191288u, 0xb971044eu},
        {3, 793800u, 0x2d69d11bu},
        {4, 2805348u, 0x2242363au},
        {5, 2558388u, 0x08fe5f4au},
        {6, 2910600u, 0xb1b5a685u},
        {8, 3308088u, 0x0cc3228au},
        {10, 2884728u, 0x80e5e83au},
        {11, 617400u, 0x04c10706u},
        {14, 9182208u, 0x12ce07d8u},
        {15, 8520708u, 0x6396f8fbu},
        {16, 10266480u, 0x2dd853e3u},
        {17, 7990920u, 0x9c0495c3u},
        {18, 7488180u, 0xe4f0f399u},
        {19, 617400u, 0x4f7eda8eu},
        {20, 794388u, 0x220d0167u},
        {21, 4154220u, 0x2d0e811bu},
        {22, 4392360u, 0x174c76c4u},
        {25, 4339440u, 0xdf93441eu},
        {27, 4075428u, 0x72329574u},
        {29, 3096408u, 0x8d5f4f00u},
        {30, 7973868u, 0xe91ccd01u},
    };
    cd.songs = {
        {0x04, 2, true},
        {0x05, 21, false},
        {0x06, 4, false},
        {0x08, 14, false},
        {0x0B, 5, false},
        {0x0D, 18, false},
        {0x0E, 3, true},
        {0x0F, 19, true},
        {0x11, 16, false},
        {0x12, 15, false},
        {0x13, 10, false},
        {0x16, 25, false},
        {0x18, 30, false},
        {0x19, 11, true},
        {0x1A, 20, true},
        {0x1B, 17, false},
        {0x1C, 22, false},
        {0x1E, 29, false},
        {0x1F, 27, false},
        {0x21, 8, false},
        {0x22, 6, false},
    };
    cd.loops = {
        {5, 396673u, 1631700u, Join::Copy, 0},
    };
    cd.volume = 57;
    return cd;
}

} // namespace neogecomp
