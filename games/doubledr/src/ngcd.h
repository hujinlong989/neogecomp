// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Double Dragon: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's 68000 program asks for tracks by number from many places, with no table by music
// command. Each command's song, recorded from the board, was matched with the disc's tracks by its notes, and with
// the program's own lists of tracks where it has them. A looped track plays to its end and starts again, as on the
// CD. Command E7: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Double Dragon (Japan) (En,Ja) (Rev 1)";
    cd.tracks = {
        {2, 4343556u, 0xc140a34eu},
        {3, 4367664u, 0x2916e144u},
        {5, 796740u, 0x33716568u},
        {6, 11217864u, 0xd4f5c526u},
        {7, 9640260u, 0x3277fb1bu},
        {8, 11833500u, 0x854b81c1u},
        {9, 10779804u, 0xa7d6e953u},
        {10, 11201988u, 0xd42bf206u},
        {11, 11866428u, 0x4bd8c1ffu},
        {12, 10920924u, 0xccd61f7cu},
        {13, 11923464u, 0xd8662429u},
        {14, 11509512u, 0x07a854adu},
        {15, 12148080u, 0xad563aafu},
        {18, 10591644u, 0xb14ff382u},
        {19, 6627348u, 0xe65992ebu},
        {20, 6907824u, 0xa0ad9d01u},
    };
    cd.songs = {
        {0xDD, 13, false},
        {0xDE, 15, false},
        {0xDF, 12, false},
        {0xE0, 10, false},
        {0xE1, 8, false},
        {0xE2, 6, false},
        {0xE3, 11, false},
        {0xE4, 18, false},
        {0xE5, 5, true},
        {0xE6, 2, false},
        {0xE8, 3, false},
        {0xE9, 9, false},
        {0xEA, 14, false},
        {0xEB, 19, false},
        {0xEC, 20, false},
        {0xED, 7, false},
    };
    cd.volume = 76;
    return cd;
}

} // namespace neogecomp
