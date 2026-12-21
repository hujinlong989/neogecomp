// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters '95: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "King of Fighters '95, The (World) (En,Ja)";
    cd.tracks = {
        {2, 2892960u, 0xbf31eb0bu},
        {3, 1985088u, 0xfc6ec552u},
        {4, 3088176u, 0x94879bb6u},
        {6, 731472u, 0x03a440fdu},
        {8, 580944u, 0xbee3228du},
        {9, 7058352u, 0x6f86132au},
        {11, 6527388u, 0xa1c854cfu},
        {13, 7056588u, 0xbd188399u},
        {16, 7056588u, 0x00004743u},
        {19, 7147140u, 0x097e7b34u},
        {21, 7056588u, 0x9770be66u},
        {23, 7056000u, 0xc8979abeu},
        {25, 7056000u, 0xa91bfd3eu},
        {27, 5733588u, 0xc3238d52u},
        {28, 3087588u, 0x60cf62a8u},
        {29, 7260624u, 0xb9d875cau},
        {31, 5733588u, 0xe1d9ff54u},
        {33, 7056000u, 0x4507b336u},
        {35, 3114636u, 0x4c80e11du},
        {36, 3088176u, 0xae36a0e4u},
        {37, 3114636u, 0xff478724u},
        {38, 3088176u, 0xcc980542u},
        {39, 5733588u, 0x619b84b7u},
        {41, 6138132u, 0x87c76599u},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x22, 9, false},
        {0x23, 11, false},
        {0x24, 13, false},
        {0x25, 16, false},
        {0x26, 19, false},
        {0x27, 21, false},
        {0x28, 23, false},
        {0x29, 25, false},
        {0x2A, 29, false},
        {0x2B, 39, true},
        {0x2C, 4, false},
        {0x2D, 27, false},
        {0x2E, 28, false},
        {0x30, 6, true},
        {0x31, 8, true},
        {0x33, 31, false},
        {0x34, 36, false},
        {0x35, 37, false},
        {0x36, 38, false},
        {0x37, 33, false},
        {0x38, 3, false},
        {0x39, 35, false},
        {0x3A, 41, true},
    };
    cd.loops = {
        {3, 187456u, 1212736u, Join::Match, 0},
        {4, 327424u, 1530080u, Join::Cut, 0},
        {9, 2778304u, 6361408u, Join::Match, 0},
        {11, 837920u, 5016352u, Join::Match, 0},
        {13, 1389152u, 6262176u, Join::Match, 0},
        {16, 3395712u, 5953984u, Join::Copy, -15},
        {19, 198464u, 6173984u, Join::Match, 0},
        {21, 3902880u, 6196032u, Join::Match, 0},
        {23, 1565568u, 6361408u, Join::Match, 0},
        {25, 1841184u, 6427552u, Join::Match, 0},
        {27, 1764000u, 4917120u, Join::Match, 0},
        {28, 606400u, 2326272u, Join::Match, 0},
        {29, 551264u, 6427552u, Join::Match, 0},
        {31, 529216u, 3324448u, Join::Copy, -12},
        {33, 1036352u, 6449600u, Join::Match, 0},
        {35, 474080u, 2271136u, Join::Match, 0},
        {36, 297696u, 2381376u, Join::Match, 0},
        {37, 716640u, 2436512u, Join::Match, 0},
        {38, 171520u, 1850848u, Join::Match, 0},
    };
    cd.volume = 92;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
