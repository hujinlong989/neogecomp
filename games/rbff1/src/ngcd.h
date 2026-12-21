// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Real Bout Fatal Fury: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Real Bout Garou Densetsu ~ Real Bout Fatal Fury (World) (En,Ja,Es,Pt)";
    cd.tracks = {
        {2, 1535856u, 0xc5f58567u},
        {3, 1995672u, 0xeb55a706u},
        {4, 1991556u, 0x69df29fdu},
        {5, 8694168u, 0xc51b24b0u},
        {6, 8849400u, 0xb0beb4d3u},
        {7, 8901144u, 0x87a1d600u},
        {8, 8624784u, 0x59a1d058u},
        {9, 1146600u, 0xc34674f1u},
        {10, 8514828u, 0x6843ee2du},
        {11, 8622432u, 0xad898af6u},
        {12, 8515416u, 0xea96c8f9u},
        {13, 3033492u, 0x7dadee58u},
        {14, 1298304u, 0xc81d2ba8u},
        {15, 8869980u, 0xff972eb9u},
        {16, 8518356u, 0x82d44106u},
        {17, 8618904u, 0x9daee1aeu},
        {18, 8854692u, 0x8ddb1c8eu},
        {19, 2533104u, 0x3fb24d53u},
        {20, 8516592u, 0xb9161d61u},
        {21, 8622432u, 0x0269cfbbu},
        {22, 8802948u, 0x3a6d1110u},
        {23, 8912904u, 0x279e572cu},
        {24, 1045464u, 0x18686658u},
        {25, 8667120u, 0xa34fc5b3u},
        {26, 8841756u, 0x1c208096u},
        {27, 1866312u, 0x915726a4u},
        {28, 3871980u, 0xf2f3b56au},
        {29, 1080744u, 0x740e9a3au},
        {30, 3135216u, 0x40bc27aeu},
        {31, 687960u, 0x9617d46eu},
        {32, 1580544u, 0x01b26e02u},
    };
    cd.songs = {
        {0x22, 3, false},
        {0x23, 4, false},
        {0x26, 15, false},
        {0x27, 17, false},
        {0x28, 8, false},
        {0x29, 10, false},
        {0x2A, 26, false},
        {0x2B, 16, false},
        {0x2C, 12, false},
        {0x2D, 21, false},
        {0x2E, 11, false},
        {0x2F, 5, false},
        {0x30, 25, false},
        {0x31, 22, false},
        {0x32, 7, false},
        {0x33, 20, false},
        {0x38, 13, false},
        {0x3D, 30, true},
        {0x3E, 32, true},
        {0x3F, 31, true},
        {0x47, 28, true},
        {0x4B, 4, false},
        {0x55, 29, true},
        {0x56, 24, true},
        {0x57, 9, true},
        {0x58, 2, true},
        {0x59, 14, true},
        {0x5A, 6, false},
        {0x5B, 18, false},
        {0x5C, 23, false},
        {0x5D, 27, true},
        {0x5E, 19, true},
    };
    cd.loops = {
        {3, 634592u, 1311968u, Join::Match, 0},
        {4, 143744u, 990912u, Join::Match, 0},
        {5, 1852224u, 5464992u, Join::Copy, -8},
        {6, 926112u, 6721440u, Join::Copy, 2},
        {7, 1137888u, 6419232u, Join::Cut, 0},
        {8, 5799168u, 7937984u, Join::Match, 0},
        {10, 2205024u, 7949024u, Join::Match, 0},
        {11, 7005280u, 7760256u, Join::Match, 0},
        {12, 976832u, 5151040u, Join::Copy, 12},
        {13, 478784u, 1748768u, Join::Cut, 0},
        {15, 2579872u, 8015168u, Join::Match, 0},
        {16, 1345056u, 7949024u, Join::Match, 0},
        {17, 3750240u, 7825088u, Join::Match, 0},
        {18, 809504u, 4564000u, Join::Cut, 0},
        {20, 2224864u, 4797568u, Join::Copy, 9},
        {21, 1102528u, 7926944u, Join::Match, 0},
        {22, 1488384u, 7937984u, Join::Match, 0},
        {23, 1113536u, 8213600u, Join::Match, 0},
        {25, 7264576u, 7949024u, Join::Match, 0},
        {26, 2072704u, 8081312u, Join::Match, 0},
    };
    cd.volume = 67;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
