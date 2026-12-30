// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Voltage Fighter Gowcaizer: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's 68000 program has a table with the track of each music
// command and how it is played (looped or once). A looped track plays to its end and starts again, as on the CD. One
// song the cartridge repeats is played once on the CD, long enough for a fight or a screen; here it repeats. Commands
// 20, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Choujin Gakuen - Gowcaizer ~ Voltage Fighter - Gowcaizer (World) (En,Ja)";
    cd.tracks = {
        {2, 717360u, 0x89665c71u},
        {3, 1146600u, 0x0cb86961u},
        {4, 953736u, 0x09306cd6u},
        {5, 2974692u, 0xbb22c64du},
        {6, 3395112u, 0x99e83deeu},
        {7, 1759296u, 0xc8fc6f9du},
        {8, 2557212u, 0x2b8febf5u},
        {9, 6322176u, 0xb6752512u},
        {10, 3439800u, 0x67795cc6u},
        {11, 3326316u, 0x3bd8e718u},
        {12, 3529176u, 0x7907411du},
        {13, 3020556u, 0x3dc57969u},
        {15, 9957192u, 0x169fc664u},
        {16, 7586376u, 0x40595fceu},
        {17, 9957192u, 0x4b2caf65u},
        {18, 8558340u, 0xfaeeb636u},
        {19, 10399368u, 0xb8fbf4e2u},
        {20, 10409952u, 0x0d6a74fcu},
        {21, 9593220u, 0xe1c7261eu},
        {22, 9179856u, 0x715d5e6fu},
        {23, 10535196u, 0x397515beu},
        {24, 5259072u, 0x232b8e10u},
        {25, 11721780u, 0x9dd753ffu},
        {26, 10445232u, 0xd310d686u},
        {27, 9152808u, 0x100b5873u},
    };
    cd.songs = {
        {0x21, 7, true},
        {0x22, 15, false},
        {0x23, 6, false},
        {0x24, 12, false},
        {0x25, 16, false},
        {0x26, 17, false},
        {0x27, 18, false},
        {0x28, 19, false},
        {0x29, 20, false},
        {0x2A, 21, false},
        {0x2B, 22, false},
        {0x2C, 2, true},
        {0x2D, 23, false},
        {0x2E, 24, false},
        {0x2F, 25, false},
        {0x30, 26, false},
        {0x31, 27, false},
        {0x32, 5, false},
        {0x33, 10, false},
        {0x34, 8, false},
        {0x35, 11, false},
        {0x36, 4, true},
        {0x37, 13, false},
        {0x38, 3, true},
        {0x39, 9, false},
    };
    cd.volume = 88;
    return cd;
}

} // namespace neogecomp
