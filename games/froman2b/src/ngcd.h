// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Idol Mahjong Final Romance 2: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: this game was a CD game first, and the music commands its
// program asks for are the disc's tracks by number. The CD plays a looped track to its end and starts it again. One
// goes back to an earlier part before the end, to the sample, and loops there (`loops`); the others start again, as
// on the CD.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Idol Mahjong - Final Romance 2 (Japan)";
    cd.tracks = {
        {2, 497448u, 0x8f48c7edu},
        {3, 1321824u, 0x014bb789u},
        {4, 2012136u, 0x05a70209u},
        {5, 2288496u, 0x2f492ca0u},
        {6, 2031540u, 0xceb7a14bu},
        {7, 5598348u, 0x8c643bafu},
        {8, 1636992u, 0xa20c358eu},
        {9, 3567984u, 0x8009ba63u},
        {10, 1984500u, 0x3dda038bu},
        {11, 6033468u, 0xf675d543u},
        {12, 2250276u, 0xdb710bdcu},
        {13, 6002304u, 0x8e5c1fb2u},
        {14, 3209304u, 0x7002916bu},
        {15, 3209304u, 0x7002916bu},
        {16, 2062704u, 0xfcdb0ea2u},
        {17, 6142836u, 0x6f183920u},
        {18, 1860432u, 0x5cabf600u},
        {19, 3482136u, 0xac4736bbu},
        {20, 2010372u, 0xa60585a3u},
        {21, 6783168u, 0xe415108au},
        {22, 1977444u, 0x071bd6f9u},
        {23, 3553872u, 0x314cb346u},
    };
    cd.songs = {
        {0x02, 2, false},
        {0x03, 3, false},
        {0x04, 4, false},
        {0x05, 5, false},
        {0x06, 6, false},
        {0x07, 7, false},
        {0x08, 8, false},
        {0x09, 9, false},
        {0x0A, 10, false},
        {0x0B, 11, false},
        {0x0C, 12, false},
        {0x0D, 13, false},
        {0x0E, 14, false},
        {0x0F, 15, false},
        {0x10, 16, false},
        {0x11, 17, false},
        {0x12, 18, false},
        {0x13, 19, false},
        {0x14, 20, false},
        {0x15, 21, false},
        {0x16, 22, false},
        {0x17, 23, false},
    };
    cd.loops = {
        {9, 1157665u, 2822400u, Join::Copy, 0},
    };
    cd.volume = 149;
    return cd;
}

} // namespace neogecomp
