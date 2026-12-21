// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Fatal Fury 3: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Garou Densetsu 3 - Road to the Final Victory ~ Fatal Fury 3 - Road to the Final Victory (World) (En,Ja,Es,Pt) (Rev 1)";
    cd.tracks = {
        {2, 2390220u, 0xea2f18f4u},
        {3, 2436084u, 0x4eea043fu},
        {4, 1985088u, 0xd54a7ed0u},
        {5, 1985088u, 0x183d5ff1u},
        {6, 1985676u, 0xdaccf6dcu},
        {7, 1985088u, 0x4628f3d5u},
        {8, 1985676u, 0x1289678du},
        {9, 1985676u, 0x2e5f0a3cu},
        {10, 1134252u, 0x33e8a012u},
        {11, 661500u, 0xcd30f174u},
        {12, 661500u, 0x8921b774u},
        {13, 684432u, 0x06e04a2cu},
        {14, 3309264u, 0xecb0046eu},
        {15, 8618316u, 0x5b66715bu},
        {17, 8617140u, 0xe7642605u},
        {18, 8617728u, 0x18734d42u},
        {19, 8511300u, 0x2f85b050u},
        {20, 8600676u, 0x0e04f717u},
        {21, 8511300u, 0x3d68b309u},
        {22, 8511300u, 0xf989a982u},
        {23, 8617140u, 0xbe9de82du},
        {24, 8617140u, 0xc27d2995u},
        {25, 8820588u, 0x0b154bb6u},
        {26, 1986264u, 0x89735617u},
        {27, 8617140u, 0x0fe5aa20u},
        {28, 8607144u, 0x7c65f4b5u},
        {29, 1712256u, 0x273eb148u},
        {31, 1985088u, 0x9790a2c1u},
        {32, 8600088u, 0x6b3cb2a9u},
        {33, 1985676u, 0x3c3fd76au},
        {34, 1595244u, 0x05d73791u},
        {35, 1184820u, 0xc0284b65u},
        {36, 1809276u, 0x8b7fb2c5u},
        {37, 8511300u, 0x52ff4e8du},
        {38, 1483524u, 0x2440313bu},
        {39, 8511888u, 0x284c46a5u},
        {40, 7611072u, 0x126f16c8u},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x22, 4, false},
        {0x23, 5, false},
        {0x24, 7, false},
        {0x25, 9, false},
        {0x26, 15, false},
        {0x27, 17, false},
        {0x28, 18, false},
        {0x29, 19, false},
        {0x2A, 28, false},
        {0x2B, 21, false},
        {0x2C, 22, false},
        {0x2D, 23, false},
        {0x2E, 24, false},
        {0x2F, 25, false},
        {0x30, 27, false},
        {0x31, 32, false},
        {0x32, 37, false},
        {0x33, 39, false},
        {0x34, 7, false},
        {0x36, 38, true},
        {0x37, 36, true},
        {0x3A, 34, true},
        {0x3B, 10, true},
        {0x3D, 14, true},
        {0x3E, 3, true},
        {0x3F, 11, true},
        {0x40, 12, true},
        {0x41, 8, false},
        {0x42, 31, false},
        {0x43, 33, false},
        {0x44, 35, true},
        {0x45, 26, false},
        {0x46, 29, true},
        {0x47, 40, true},
        {0x4A, 20, false},
        {0x4B, 6, false},
        {0x4C, 13, true},
    };
    cd.loops = {
        {4, 295904u, 1311968u, Join::Match, 0},
        {5, 705600u, 1356064u, Join::Match, 0},
        {6, 231552u, 1146592u, Join::Match, 0},
        {7, 452032u, 1190688u, Join::Match, 0},
        {8, 760736u, 1356064u, Join::Match, 0},
        {9, 231552u, 1289920u, Join::Match, 0},
        {15, 1808128u, 8037216u, Join::Match, 0},
        {17, 2833440u, 7849792u, Join::Match, 0},
        {18, 2524704u, 7582976u, Join::Match, 0},
        {19, 2260128u, 7827744u, Join::Match, 0},
        {20, 2155200u, 6007584u, Join::Copy, -14},
        {21, 1334048u, 7949024u, Join::Match, 0},
        {22, 970560u, 5146112u, Join::Cut, 0},
        {23, 1003296u, 7949024u, Join::Match, 0},
        {24, 5060480u, 7893888u, Join::Match, 0},
        {25, 1874272u, 5490208u, Join::Copy, -1},
        {26, 286656u, 1356064u, Join::Match, 0},
        {27, 7136256u, 7820672u, Join::Match, 0},
        {28, 3693376u, 7971072u, Join::Match, 0},
        {31, 595360u, 1212736u, Join::Match, 0},
        {32, 1830176u, 7805696u, Join::Match, 0},
        {33, 496128u, 1245824u, Join::Match, 0},
        {37, 635008u, 5815264u, Join::Copy, 7},
        {39, 2225344u, 4798880u, Join::Cut, 0},
    };
    cd.volume = 94;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
