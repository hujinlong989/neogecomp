// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Fatal Fury: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Garou Densetsu - Shukumei no Tatakai ~ Fatal Fury - King of Fighters (Japan) (En,Ja)";
    cd.tracks = {
        {2, 11043816u, 0x7663de8bu},
        {3, 11025000u, 0x18f623dfu},
        {4, 3088176u, 0x30e2e046u},
        {5, 1360632u, 0xb76b1dfau},
        {6, 12938352u, 0x18eaf21au},
        {7, 638568u, 0x950c25dbu},
        {8, 11976972u, 0x99b64eabu},
        {9, 12189828u, 0xfacc09a2u},
        {10, 5990544u, 0x47ba5061u},
        {11, 515088u, 0x324bd3cdu},
        {12, 12687276u, 0x46a1ac4du},
        {13, 11838792u, 0xf32bef0eu},
        {14, 12083988u, 0xf918060bu},
        {15, 909636u, 0xfa6fa326u},
        {16, 557424u, 0x46ca7b68u},
        {17, 3372768u, 0x6d5ad0bau},
        {18, 603876u, 0x19b663ffu},
        {19, 2954112u, 0xca6557f9u},
        {20, 569772u, 0x82f58392u},
        {21, 585648u, 0x5771e8adu},
        {22, 963144u, 0xf5f9f168u},
        {23, 969024u, 0x0f9ea1dfu},
        {25, 12204528u, 0xb0032c1au},
        {26, 5658324u, 0x23dddc95u},
        {27, 3108168u, 0x7feaf818u},
        {28, 3072300u, 0x94f69ffcu},
        {29, 6045228u, 0x657ff1c2u},
        {30, 1398852u, 0xea23878eu},
        {32, 6766116u, 0x889a5c54u},
        {33, 1610532u, 0x15da2dd1u},
    };
    cd.songs = {
        {0x25, 2, false},
        {0x30, 3, false},
        {0x31, 4, false},
        {0x32, 25, false},
        {0x33, 5, true},
        {0x34, 6, false},
        {0x35, 7, true},
        {0x36, 8, false},
        {0x37, 9, false},
        {0x38, 10, false},
        {0x39, 11, true},
        {0x3A, 12, false},
        {0x3C, 13, false},
        {0x3F, 14, false},
        {0x40, 15, true},
        {0x41, 16, true},
        {0x42, 17, false},
        {0x43, 18, true},
        {0x44, 19, false},
        {0x45, 26, false},
        {0x46, 27, false},
        {0x47, 28, false},
        {0x48, 20, true},
        {0x49, 21, true},
        {0x4B, 22, true},
        {0x4C, 23, true},
        {0x4D, 29, true},
        {0x4E, 33, true},
        {0x50, 30, true},
        {0x52, 32, true},
    };
    cd.loops = {
        {2, 3131104u, 10165024u, Join::Match, 0},
        {3, 132320u, 3160224u, Join::Copy, 7},
        {4, 44128u, 1294368u, Join::Copy, 2},
        {6, 44128u, 4826016u, Join::Copy, 13},
        {8, 264608u, 7648928u, Join::Copy, -6},
        {9, 176416u, 2990016u, Join::Copy, 11},
        {10, 837920u, 3768288u, Join::Copy, 5},
        {12, 4101312u, 7031744u, Join::Copy, 12},
        {13, 7056000u, 10769888u, Join::Copy, 6},
        {14, 4983328u, 7100544u, Join::Copy, -11},
        {17, 44128u, 1020896u, Join::Copy, -3},
        {19, 1256864u, 2370368u, Join::Match, 0},
        {25, 5997600u, 11330784u, Join::Copy, -12},
        {26, 2436544u, 5016352u, Join::Match, 0},
        {27, 1444288u, 2458560u, Join::Match, 0},
        {28, 176416u, 1426752u, Join::Copy, -15},
    };
    cd.volume = 86;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
