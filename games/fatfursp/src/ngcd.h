// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Fatal Fury Special: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Garou Densetsu Special ~ Fatal Fury Special (World) (En,Ja) (Rev 1)";
    cd.tracks = {
        {2, 986664u, 0x11e7ca04u},
        {3, 1029000u, 0x3ac9721fu},
        {4, 5817084u, 0x439020bcu},
        {5, 1799280u, 0x8041c8ffu},
        {6, 5349036u, 0x48a79f55u},
        {7, 1080156u, 0x786c1186u},
        {8, 756168u, 0x6f13eafdu},
        {9, 5640096u, 0x0f960a71u},
        {10, 8491308u, 0xf9d0fa44u},
        {11, 8516592u, 0xdb92e075u},
        {12, 8621844u, 0x3ca8ac07u},
        {13, 8604792u, 0x0980b41cu},
        {14, 8624196u, 0xd39752a2u},
        {15, 8698872u, 0x921b5654u},
        {16, 8579508u, 0xdc369db5u},
        {17, 8548932u, 0x44e50ef2u},
        {18, 8555988u, 0x5dcaef3fu},
        {19, 8492484u, 0xf83dc97bu},
        {20, 8565984u, 0xdce52e16u},
        {21, 8580684u, 0xfe60b2f9u},
        {22, 5638332u, 0x74bee513u},
        {23, 8671236u, 0xc534a8ecu},
        {24, 8642424u, 0x3b094e2cu},
        {25, 8613612u, 0x8989ae66u},
        {26, 8565984u, 0x316da47cu},
        {27, 7630476u, 0x3b794950u},
    };
    cd.songs = {
        {0x23, 4, false},
        {0x24, 5, false},
        {0x25, 6, false},
        {0x2D, 8, true},
        {0x2E, 7, true},
        {0x2F, 9, false},
        {0x30, 10, false},
        {0x31, 11, false},
        {0x32, 12, false},
        {0x33, 13, false},
        {0x34, 14, false},
        {0x35, 15, false},
        {0x36, 16, false},
        {0x37, 17, false},
        {0x38, 18, false},
        {0x39, 19, false},
        {0x3A, 20, false},
        {0x3B, 21, false},
        {0x3D, 22, false},
        {0x42, 23, false},
        {0x43, 24, false},
        {0x44, 25, false},
        {0x45, 26, false},
        {0x46, 2, true},
        {0x47, 3, true},
        {0x48, 27, true},
    };
    cd.loops = {
        {4, 181088u, 3114112u, Join::Cut, 0},
        {5, 374880u, 926080u, Join::Match, 0},
        {6, 132320u, 1592672u, Join::Copy, -10},
        {9, 444992u, 1107072u, Join::Cut, 0},
        {10, 5402272u, 7695424u, Join::Match, 0},
        {11, 1058400u, 7750560u, Join::Match, 0},
        {12, 509024u, 4239040u, Join::Cut, 0},
        {13, 2966272u, 5871040u, Join::Cut, 0},
        {14, 2671072u, 5207776u, Join::Cut, 0},
        {15, 3274432u, 7761600u, Join::Match, 0},
        {16, 4487200u, 7750560u, Join::Match, 0},
        {17, 4443104u, 7651328u, Join::Match, 0},
        {18, 3616224u, 7541088u, Join::Match, 0},
        {19, 1444448u, 6088992u, Join::Cut, 0},
        {20, 566848u, 3737280u, Join::Cut, 0},
        {21, 134944u, 4567168u, Join::Cut, 0},
        {22, 970208u, 2914080u, Join::Copy, 12},
        {23, 5137664u, 7673376u, Join::Match, 0},
        {24, 3142144u, 7695424u, Join::Match, 0},
        {25, 4410016u, 7673376u, Join::Match, 0},
        {26, 785920u, 5025152u, Join::Cut, 0},
    };
    cd.volume = 100;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
