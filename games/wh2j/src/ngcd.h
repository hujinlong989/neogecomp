// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// World Heroes 2 Jet: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program has four bytes a music command, the track and how it is played
// (80, 84: looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. 2 songs the
// cartridge repeats are played once on the CD, long enough for a fight or a screen; here they repeat. Commands 14,
// 39, 40, 42: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "World Heroes 2 Jet (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1587600u, 0x0a3075e1u},
        {3, 2725380u, 0xa7e62710u},
        {4, 794388u, 0x16e4f2a8u},
        {5, 833196u, 0xbfde4d59u},
        {6, 1862784u, 0xdcf07f03u},
        {7, 2466660u, 0x836f55bfu},
        {8, 790272u, 0xf9654284u},
        {9, 833784u, 0xdb4e5524u},
        {10, 1140720u, 0x54900e07u},
        {11, 1278900u, 0x89371f2fu},
        {12, 9543240u, 0x7c366e96u},
        {13, 9809016u, 0x20820729u},
        {14, 8557164u, 0x13942f69u},
        {15, 2073288u, 0x376486f8u},
        {16, 1536444u, 0x561ce9d6u},
        {17, 8584212u, 0xef6fd77au},
        {18, 7912128u, 0xc6470385u},
        {19, 8625372u, 0x4f02ef9au},
        {20, 9314508u, 0x122d6876u},
        {21, 9657900u, 0x062f43b2u},
        {22, 877884u, 0x8f09d450u},
        {23, 922572u, 0xcb5b4da8u},
        {24, 8601264u, 0xc2b523ceu},
        {25, 1407672u, 0x41a22194u},
        {26, 879060u, 0x2c69486du},
        {27, 1761648u, 0xf23bc2dau},
        {28, 9436224u, 0x049eb65au},
        {29, 1699908u, 0xbeb692cdu},
        {30, 1541148u, 0xce0aa014u},
        {31, 1804572u, 0x4b63b420u},
        {32, 1411788u, 0x5a844b38u},
        {33, 1544088u, 0xa5076359u},
        {34, 6871368u, 0x66aff903u},
    };
    cd.songs = {
        {0x04, 13, false},
        {0x06, 12, false},
        {0x0A, 28, false},
        {0x0B, 21, false},
        {0x0C, 19, false},
        {0x0D, 14, false},
        {0x0E, 32, true},
        {0x0F, 33, true},
        {0x10, 18, false},
        {0x11, 6, true},
        {0x12, 11, true},
        {0x13, 27, true},
        {0x15, 4, true},
        {0x16, 5, true},
        {0x17, 24, false},
        {0x18, 17, false},
        {0x19, 2, true},
        {0x1A, 20, false},
        {0x1B, 29, true},
        {0x1C, 34, false},
        {0x1D, 30, true},
        {0x1E, 7, false},
        {0x1F, 31, true},
        {0x2E, 8, true},
        {0x2F, 10, true},
        {0x30, 15, false},
        {0x31, 3, false},
        {0x32, 25, true},
        {0x33, 22, true},
        {0x34, 23, true},
        {0x35, 9, true},
        {0x36, 26, true},
        {0x37, 16, true},
    };
    cd.volume = 69;
    return cd;
}

} // namespace neogecomp
