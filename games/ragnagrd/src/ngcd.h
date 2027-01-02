// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ragnagard: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's 68000 program asks for tracks by number from many places, with no table by music command.
// Each command's song, recorded from the board, was matched with the disc's tracks by its notes, and with the
// program's own lists of tracks where it has them. The CD plays a looped track to its end and starts it again. 10 go
// back to an earlier part before the end, to the sample, and loop there (`loops`); the others start again, as on the
// CD. Tracks 11, 14 are the cartridge's own music recorded, so they are left to the board. Commands 20, 24, 35, 5F:
// no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Shinouken ~ Ragnagard (Japan) (En,Ja,Es)";
    cd.tracks = {
        {2, 1910412u, 0x358ae619u},
        {4, 2120916u, 0xa36ba90cu},
        {5, 722064u, 0x5d534dafu},
        {8, 3382764u, 0x774602e6u},
        {9, 2685984u, 0x65f40d5eu},
        {10, 2470776u, 0xcc26d49fu},
        {12, 839076u, 0xdd7692f8u},
        {13, 389256u, 0xc806d035u},
        {15, 11950512u, 0xb581e2ebu},
        {16, 12261564u, 0xc0a0943cu},
        {17, 11775288u, 0xd9804135u},
        {18, 11863488u, 0x38108520u},
        {19, 12083400u, 0x269a062eu},
        {20, 11197872u, 0x6ca2acaeu},
        {21, 12744900u, 0x24e1d641u},
        {22, 12084576u, 0x1877c2fau},
        {23, 11772348u, 0x8c449efeu},
        {24, 11576544u, 0x3bfcfb85u},
        {25, 12085164u, 0x96da314eu},
    };
    cd.songs = {
        {0x21, 19, false},
        {0x23, 23, false},
        {0x25, 4, false},
        {0x26, 12, false},
        {0x27, 13, true},
        {0x28, 18, false},
        {0x29, 5, false},
        {0x2A, 22, false},
        {0x2B, 24, false},
        {0x2C, 20, false},
        {0x2D, 21, false},
        {0x2F, 16, false},
        {0x30, 15, false},
        {0x31, 17, false},
        {0x32, 25, false},
        {0x33, 2, false},
        {0x34, 8, false},
        {0x36, 8, false},
        {0x37, 9, false},
        {0x38, 10, false},
    };
    cd.loops = {
        {9, 750353u, 2160900u, Join::Copy, 0},
        {10, 529159u, 1940400u, Join::Copy, 0},
        {15, 725457u, 10848600u, Join::Copy, 0},
        {17, 1230420u, 7629300u, Join::Copy, 0},
        {18, 852858u, 5027400u, Join::Copy, 0},
        {19, 1932481u, 9790200u, Join::Copy, 0},
        {21, 925244u, 10407600u, Join::Copy, 0},
        {22, 570219u, 10495800u, Join::Copy, 0},
        {23, 838101u, 7938000u, Join::Copy, 0},
        {25, 794454u, 10319400u, Join::Copy, 0},
    };
    cd.volume = 83;
    return cd;
}

} // namespace neogecomp
