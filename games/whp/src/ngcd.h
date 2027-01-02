// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// World Heroes Perfect: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program has four bytes a music command, the track and how it is played
// (80, 84: looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. 2 songs the
// cartridge repeats are played once on the CD, long enough for a fight or a screen; here they repeat. Command 13: no
// track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "World Heroes Perfect (Export) (En,Ja) (Rev 1)";
    cd.tracks = {
        {2, 764988u, 0x92c74121u},
        {3, 1532328u, 0x90061f26u},
        {4, 1731072u, 0x2d535300u},
        {5, 8591268u, 0x46e207dbu},
        {6, 8586564u, 0xddd4660bu},
        {7, 8553048u, 0xc4bfd8a8u},
        {8, 8366652u, 0xa5e5e533u},
        {9, 8791188u, 0x30240443u},
        {10, 8848812u, 0x819a43c3u},
        {11, 9345084u, 0xe0cac06eu},
        {12, 604464u, 0xcd421a88u},
        {13, 2023308u, 0x20128d5bu},
        {14, 647388u, 0xa51de29du},
        {15, 700308u, 0x6e5901b7u},
        {16, 974904u, 0x3b3dd515u},
        {17, 688548u, 0x87a9863bu},
        {18, 1922760u, 0x72c07098u},
        {19, 8692404u, 0x8074529au},
        {20, 9608508u, 0xc671f99eu},
        {21, 8348424u, 0x8154b722u},
        {22, 1839852u, 0xe61dd931u},
        {23, 8596560u, 0x370a2e39u},
        {24, 2149728u, 0x3d0e6027u},
        {25, 8601852u, 0xd2aaff34u},
        {26, 1828092u, 0xd2c30da2u},
        {27, 1406496u, 0xdca49cf7u},
        {28, 1943340u, 0x7a8e3399u},
        {29, 1971564u, 0x89c26efbu},
        {30, 2580732u, 0x4a4c5b39u},
        {31, 1929816u, 0xed32dca0u},
        {32, 3789072u, 0x0ede7ae0u},
        {33, 3824940u, 0xc0392a03u},
        {34, 3691464u, 0x418148bdu},
        {35, 2591316u, 0xaa4e5048u},
        {36, 5577768u, 0xa3ecab82u},
        {37, 1706964u, 0x192d613au},
        {38, 1719900u, 0xa13ddad8u},
        {39, 2581908u, 0x1cec6035u},
        {40, 1860432u, 0x47b8695du},
        {41, 3302208u, 0xb8f3a6a4u},
        {42, 3846108u, 0x80c10fe3u},
        {43, 1956276u, 0x674e4110u},
        {44, 3712044u, 0x16749aa7u},
        {45, 2456076u, 0x8e0db47fu},
        {46, 3739680u, 0x5774be76u},
        {47, 3794364u, 0xd1d9025cu},
    };
    cd.songs = {
        {0x04, 11, false},
        {0x06, 23, false},
        {0x07, 10, false},
        {0x08, 46, false},
        {0x09, 9, false},
        {0x0A, 17, true},
        {0x0B, 18, false},
        {0x0C, 20, false},
        {0x0D, 21, false},
        {0x0E, 19, false},
        {0x0F, 37, true},
        {0x10, 16, true},
        {0x11, 4, false},
        {0x12, 24, true},
        {0x14, 39, false},
        {0x15, 30, false},
        {0x16, 12, true},
        {0x18, 35, false},
        {0x19, 2, true},
        {0x1A, 13, false},
        {0x1B, 14, true},
        {0x1C, 15, true},
        {0x20, 7, false},
        {0x21, 5, false},
        {0x22, 32, false},
        {0x23, 44, false},
        {0x24, 6, false},
        {0x25, 25, false},
        {0x26, 33, false},
        {0x27, 47, false},
        {0x28, 41, false},
        {0x29, 42, false},
        {0x2A, 34, false},
        {0x2B, 45, false},
        {0x30, 36, false},
        {0x31, 38, false},
        {0x32, 8, false},
        {0x33, 28, false},
        {0x34, 43, false},
        {0x35, 29, false},
        {0x36, 31, false},
        {0x37, 26, true},
        {0x38, 27, false},
        {0x39, 40, false},
        {0x3A, 3, true},
        {0x3B, 22, true},
    };
    cd.volume = 96;
    return cd;
}

} // namespace neogecomp
