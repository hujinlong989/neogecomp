// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Far East of Eden: Kabuki Klash: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program keeps the cartridge's table of command
// types, with a type of its own for a command that plays a track, and two bytes a command after it: how (looped or
// once) and the track. A looped track plays to its end and starts again, as on the CD. 3 songs the cartridge repeats
// are played once on the CD, long enough for a fight or a screen; here they repeat. Commands 34, 5F: no track, the
// board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Far East of Eden - Tengai Makyou Shinden ~ Far East of Eden - Kabuki Klash (Japan) (En,Ja)";
    cd.tracks = {
        {2, 2205588u, 0x5fbb8120u},
        {3, 7056000u, 0xc29d1f47u},
        {4, 7056588u, 0x3523f36bu},
        {5, 7056000u, 0xe67c7610u},
        {6, 7056000u, 0xf2d4af8cu},
        {7, 662088u, 0x61b6e51du},
        {8, 3969588u, 0x4212140fu},
        {9, 7056588u, 0x99b51345u},
        {10, 7056588u, 0x0681e501u},
        {11, 7056588u, 0x133f95c2u},
        {12, 7056588u, 0xdacf9ccau},
        {13, 7056588u, 0x12e0a3a7u},
        {14, 7056588u, 0x2ad98915u},
        {15, 7056588u, 0x4b2f77a7u},
        {16, 7056588u, 0xa1b13cefu},
        {17, 662088u, 0xec295bd7u},
        {18, 662088u, 0x1eefa07eu},
        {19, 662088u, 0xd2b24bb2u},
        {20, 662088u, 0x85315333u},
        {21, 3087588u, 0xb9efbae8u},
        {22, 2867088u, 0x08da3531u},
        {23, 662088u, 0xfad77a18u},
        {24, 662088u, 0x1600d065u},
        {25, 1764588u, 0x41128d7au},
        {26, 1764588u, 0xa4879f9eu},
        {27, 1764588u, 0x89a82d0au},
        {28, 1764588u, 0x95d5379bu},
        {29, 1764588u, 0xd0ada819u},
        {30, 1764588u, 0xceb8d76fu},
        {31, 1764588u, 0x9a6038d6u},
        {32, 1764588u, 0xf28d6340u},
        {34, 11025588u, 0x6a694079u},
    };
    cd.songs = {
        {0x21, 2, false},
        {0x22, 3, false},
        {0x23, 4, false},
        {0x24, 5, false},
        {0x25, 6, false},
        {0x26, 9, false},
        {0x27, 10, false},
        {0x28, 11, false},
        {0x29, 12, false},
        {0x2A, 13, false},
        {0x2B, 14, false},
        {0x2C, 15, false},
        {0x2D, 16, false},
        {0x2E, 8, false},
        {0x2F, 7, true},
        {0x30, 17, true},
        {0x31, 18, true},
        {0x32, 19, true},
        {0x33, 20, true},
        {0x35, 21, false},
        {0x36, 22, false},
        {0x37, 23, true},
        {0x38, 24, true},
        {0x39, 34, false},
        {0x3A, 25, true},
        {0x3B, 26, true},
        {0x3C, 27, true},
        {0x3D, 28, true},
        {0x3E, 29, true},
        {0x3F, 30, true},
        {0x40, 31, true},
        {0x41, 32, true},
    };
    cd.volume = 82;
    return cd;
}

} // namespace neogecomp
