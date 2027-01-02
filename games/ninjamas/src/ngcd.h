// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Master's: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. The CD plays a looped track to its end and starts it again. 2 go back to an earlier
// part before the end, to the sample, and loop there (`loops`); the others start again, as on the CD. 16 songs the
// cartridge repeats are played once on the CD, long enough for a fight or a screen; here they repeat.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Ninja Master's - Haou Ninpou Chou (Japan) (En,Ja)";
    cd.tracks = {
        {2, 2659524u, 0x5c3a07dau},
        {3, 4188912u, 0xc514daa2u},
        {4, 6893124u, 0x68ca6a34u},
        {5, 9503256u, 0x94a0f1d8u},
        {6, 8594208u, 0xcfb21345u},
        {7, 8912316u, 0xf68112a5u},
        {8, 9029916u, 0x3ec7877au},
        {9, 8999340u, 0x84eecb23u},
        {10, 9890160u, 0xad878639u},
        {11, 660324u, 0xb4b27878u},
        {12, 4787496u, 0xe0689a59u},
        {13, 803796u, 0x7137f796u},
        {14, 1227744u, 0xefccd97bu},
        {15, 8934072u, 0x4291794eu},
        {16, 9086952u, 0x886d5898u},
        {17, 8909376u, 0x2dd12339u},
        {18, 8941128u, 0xf54b7ce7u},
        {19, 8882916u, 0x22b99ef9u},
        {20, 8731212u, 0xb2e7163eu},
        {21, 670908u, 0x4d602e81u},
        {22, 4096008u, 0x79280111u},
        {23, 4092480u, 0xa0ca5bc0u},
        {24, 2279676u, 0xf3ae9455u},
        {25, 2387868u, 0xfd8924bau},
        {26, 2324952u, 0x87de6f4bu},
        {27, 3366300u, 0xddfbf1ebu},
        {28, 2710680u, 0x19297c0du},
        {29, 2610720u, 0xebdc321bu},
        {30, 2200296u, 0xe632bf64u},
        {31, 3473316u, 0x02d14ea2u},
        {32, 2607192u, 0xbb7be2e4u},
        {33, 2239692u, 0x9ae78e57u},
        {34, 2212056u, 0xc8008f85u},
        {35, 2217348u, 0xaf0c4de2u},
        {36, 4581108u, 0x3933e128u},
    };
    cd.songs = {
        {0xC0, 5, false},
        {0xC1, 6, false},
        {0xC2, 7, false},
        {0xC3, 8, false},
        {0xC4, 9, false},
        {0xC5, 10, false},
        {0xC6, 15, false},
        {0xC7, 16, false},
        {0xC8, 17, false},
        {0xC9, 18, false},
        {0xCA, 19, false},
        {0xCB, 20, false},
        {0xD0, 2, false},
        {0xD1, 3, false},
        {0xD2, 12, false},
        {0xD3, 13, true},
        {0xD4, 11, true},
        {0xD5, 14, true},
        {0xD6, 21, true},
        {0xD7, 36, false},
        {0xD8, 22, false},
        {0xD9, 23, false},
        {0xE0, 24, false},
        {0xE1, 25, false},
        {0xE2, 26, false},
        {0xE3, 27, false},
        {0xE4, 28, false},
        {0xE5, 29, false},
        {0xE6, 30, false},
        {0xE7, 31, false},
        {0xE8, 32, false},
        {0xE9, 33, false},
        {0xEA, 34, true},
        {0xEB, 35, false},
        {0xEE, 4, false},
    };
    cd.loops = {
        {3, 1592760u, 3263400u, Join::Copy, 0},
        {31, 914027u, 2425500u, Join::Copy, 0},
    };
    cd.volume = 70;
    return cd;
}

} // namespace neogecomp
