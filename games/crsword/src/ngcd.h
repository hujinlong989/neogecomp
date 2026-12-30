// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Crossed Swords: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. 4 songs the cartridge
// repeats are played once on the CD, long enough for a fight or a screen; here they repeat. Commands 0F, 23: no
// track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Crossed Swords (Japan)";
    cd.tracks = {
        {2, 1940400u, 0xdd876febu},
        {3, 2805348u, 0x5a25082eu},
        {4, 1984500u, 0x775bbbd0u},
        {5, 2831808u, 0xc563a9e4u},
        {6, 4895100u, 0x32f360e6u},
        {7, 1323000u, 0x300443f9u},
        {8, 3757320u, 0x9e6cbdccu},
        {9, 1896888u, 0x3c92a274u},
        {10, 5398428u, 0x971c3651u},
        {11, 3042900u, 0x552dd832u},
        {12, 1631700u, 0x81fa274eu},
        {13, 1764000u, 0x8b7257ebu},
        {14, 1014300u, 0x58ca8087u},
        {15, 793800u, 0x1002cff3u},
        {16, 7514640u, 0x33f766a2u},
        {17, 9843120u, 0xcb5a66d9u},
        {18, 7197120u, 0x990f974cu},
        {19, 8625960u, 0xda7d1029u},
        {20, 9684360u, 0x71409932u},
        {21, 9790200u, 0xb3020082u},
        {22, 10478160u, 0x33166533u},
        {23, 8229648u, 0x5c7a6204u},
        {24, 9552060u, 0xa124aa26u},
        {25, 9552060u, 0x2ff4f30fu},
        {26, 1852200u, 0x3840c89bu},
        {27, 6721428u, 0xfa1b5545u},
    };
    cd.songs = {
        {0x04, 2, false},
        {0x05, 19, false},
        {0x06, 4, false},
        {0x07, 17, false},
        {0x08, 5, false},
        {0x09, 14, true},
        {0x0A, 18, false},
        {0x0B, 16, false},
        {0x0C, 9, true},
        {0x0D, 21, false},
        {0x0E, 22, false},
        {0x10, 20, false},
        {0x11, 27, false},
        {0x12, 15, true},
        {0x13, 26, true},
        {0x14, 24, false},
        {0x16, 25, false},
        {0x17, 11, false},
        {0x18, 6, false},
        {0x19, 3, false},
        {0x1A, 13, true},
        {0x1B, 23, false},
        {0x1C, 12, true},
        {0x1D, 10, false},
        {0x1E, 7, true},
        {0x1F, 8, false},
    };
    cd.volume = 123;
    return cd;
}

} // namespace neogecomp
