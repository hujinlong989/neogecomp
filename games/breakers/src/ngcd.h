// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Breakers: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Breakers (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1726956u, 0x28c263c4u},
        {3, 8804124u, 0xb47a5fdau},
        {4, 8802360u, 0xb13f07d9u},
        {5, 648564u, 0x0d7022e2u},
        {6, 626808u, 0x9fb35e81u},
        {7, 1014300u, 0x12243aa1u},
        {8, 647976u, 0xe96ca9c5u},
        {9, 8805300u, 0x5fe4bfd7u},
        {10, 8801772u, 0x6f5fe489u},
        {11, 8810592u, 0xc6e3dca9u},
        {12, 8804124u, 0xf8e34df8u},
        {13, 8802360u, 0x92e1f08eu},
        {14, 8804124u, 0x9546e3c6u},
        {15, 8802948u, 0xc813b36cu},
        {16, 8804712u, 0xc79a3aa2u},
        {17, 8804124u, 0x857754feu},
        {18, 9174564u, 0xb7dc3f73u},
        {19, 3440388u, 0x353334a7u},
        {20, 580356u, 0xe6ec4620u},
        {21, 626808u, 0x7e1e6009u},
        {22, 626808u, 0x6eea09d8u},
        {23, 627396u, 0xc0a530cfu},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x22, 3, false},
        {0x23, 4, false},
        {0x24, 5, true},
        {0x25, 6, true},
        {0x26, 7, true},
        {0x27, 8, true},
        {0x28, 9, false},
        {0x29, 10, false},
        {0x2A, 11, false},
        {0x2B, 12, false},
        {0x2C, 13, false},
        {0x2D, 14, false},
        {0x2E, 15, false},
        {0x2F, 16, false},
        {0x30, 17, false},
        {0x31, 18, true},
        {0x32, 19, true},
        {0x33, 20, true},
        {0x34, 21, true},
        {0x35, 22, true},
        {0x36, 23, true},
    };
    cd.loops = {
        {3, 1323008u, 4701312u, Join::Copy, -8},
        {4, 6559872u, 7971072u, Join::Match, 0},
        {9, 1189376u, 7455968u, Join::Match, 0},
        {10, 7017184u, 7971072u, Join::Match, 0},
        {11, 6934720u, 7993120u, Join::Match, 0},
        {12, 4906112u, 7728512u, Join::Match, 0},
        {13, 6693472u, 7868320u, Join::Match, 0},
        {14, 6399776u, 7868320u, Join::Match, 0},
        {15, 5120736u, 7378656u, Join::Match, 0},
        {16, 6740672u, 7883744u, Join::Match, 0},
        {17, 440832u, 7595616u, Join::Match, 0},
    };
    cd.volume = 39;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
