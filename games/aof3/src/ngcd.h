// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Art of Fighting 3: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Art of Fighting - Ryuuko no Ken Gaiden ~ The Path of the Warrior - Art of Fighting 3 (World) (En,Ja,Es,Pt)";
    cd.tracks = {
        {2, 736176u, 0x3395a7f3u},
        {4, 1379448u, 0x05f20a12u},
        {5, 2260272u, 0x38eda619u},
        {6, 2213232u, 0x03a2fbabu},
        {7, 1744596u, 0x0c87344fu},
        {8, 3061128u, 0x2a94b0f1u},
        {9, 3075828u, 0x99a4ae4cu},
        {10, 1806924u, 0xd93d10bcu},
        {11, 10443468u, 0xe5ee2d98u},
        {12, 10620456u, 0xc2d5d5afu},
        {13, 10178280u, 0xb5695420u},
        {14, 10813908u, 0x5c9c4602u},
        {15, 9422112u, 0xc0da8405u},
        {16, 10575768u, 0xfdbbde6au},
        {17, 680316u, 0xc5abac38u},
        {18, 594468u, 0x10b40311u},
        {19, 10077144u, 0x173dc4c7u},
        {20, 10646328u, 0x74af91c4u},
        {21, 10190628u, 0xb7681f3du},
        {22, 9791376u, 0x31db2986u},
        {23, 9674364u, 0x9fff0204u},
        {24, 3048780u, 0xfd3c9272u},
        {25, 4267116u, 0x1080b803u},
        {26, 1083096u, 0x039efa92u},
        {27, 810264u, 0xd1786d8cu},
    };
    cd.songs = {
        {0x21, 4, true},
        {0x22, 24, false},
        {0x23, 12, false},
        {0x24, 15, false},
        {0x25, 16, false},
        {0x26, 19, false},
        {0x27, 13, false},
        {0x28, 20, false},
        {0x2A, 21, false},
        {0x2B, 14, false},
        {0x2C, 23, false},
        {0x2D, 22, false},
        {0x2E, 11, false},
        {0x2F, 2, true},
        {0x30, 5, false},
        {0x31, 9, false},
        {0x32, 10, false},
        {0x33, 26, true},
        {0x34, 18, true},
        {0x35, 25, true},
        {0x36, 8, false},
        {0x37, 6, false},
        {0x38, 7, false},
        {0x39, 25, true},
        {0x3A, 4, true},
        {0x3B, 17, true},
        {0x3C, 27, true},
    };
    cd.loops = {
        {5, 374848u, 1256832u, Join::Match, 0},
        {6, 683552u, 1367072u, Join::Match, 0},
        {7, 167552u, 818496u, Join::Match, 0},
        {8, 518176u, 2160896u, Join::Match, 0},
        {9, 132320u, 962240u, Join::Copy, -16},
        {10, 286656u, 970176u, Join::Match, 0},
        {11, 2050656u, 2733376u, Join::Copy, 9},
        {12, 6405536u, 9514560u, Join::Match, 0},
        {13, 132320u, 7013856u, Join::Copy, 15},
        {14, 1918368u, 9889408u, Join::Match, 0},
        {15, 3858752u, 8709728u, Join::Match, 0},
        {16, 5303040u, 9823264u, Join::Match, 0},
        {19, 4840000u, 9227904u, Join::Match, 0},
        {20, 1244704u, 8168992u, Join::Cut, 0},
        {21, 147744u, 7087008u, Join::Cut, 0},
        {22, 3573152u, 7757792u, Join::Cut, 0},
        {23, 3318528u, 8588448u, Join::Match, 0},
        {24, 1025344u, 2260096u, Join::Match, 0},
    };
    cd.volume = 70;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
