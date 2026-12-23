// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Fatal Fury 2: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Garou Densetsu 2 ~ Fatal Fury 2 (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1257144u, 0xb7d53d2eu},
        {3, 1186584u, 0x0221fcaau},
        {4, 5817084u, 0x439020bcu},
        {5, 1799280u, 0x8041c8ffu},
        {6, 8491308u, 0xf9d0fa44u},
        {7, 8516592u, 0xdb92e075u},
        {8, 8621844u, 0x3ca8ac07u},
        {9, 8604792u, 0x0980b41cu},
        {10, 8624196u, 0xd39752a2u},
        {11, 8698872u, 0x921b5654u},
        {12, 8579508u, 0xdc369db5u},
        {13, 8548932u, 0x44e50ef2u},
        {14, 5349036u, 0x48a79f55u},
        {15, 8555988u, 0x5dcaef3fu},
        {16, 8492484u, 0xf83dc97bu},
        {17, 8565984u, 0xdce52e16u},
        {18, 8580684u, 0xfe60b2f9u},
        {19, 5375496u, 0x7a50e729u},
        {20, 5638332u, 0x74bee513u},
        {21, 2549568u, 0xa6918010u},
        {22, 1080156u, 0x786c1186u},
        {23, 756168u, 0x6f13eafdu},
        {24, 5640096u, 0x0f960a71u},
        {25, 890820u, 0x0998c0cau},
        {26, 1178940u, 0xf6e6fec5u},
        {27, 5611872u, 0xfd0bc33eu},
    };
    cd.songs = {
        {0x22, 2, true},
        {0x23, 4, false},
        {0x24, 5, false},
        {0x25, 14, false},
        {0x27, 21, false},
        {0x28, 25, true},
        {0x29, 26, true},
        {0x2A, 27, true},
        {0x2D, 23, true},
        {0x2E, 22, true},
        {0x2F, 24, false},
        {0x30, 6, false},
        {0x31, 7, false},
        {0x32, 8, false},
        {0x33, 9, false},
        {0x34, 10, false},
        {0x35, 11, false},
        {0x36, 12, false},
        {0x37, 13, false},
        {0x38, 15, false},
        {0x39, 16, false},
        {0x3A, 17, false},
        {0x3B, 18, true},
        {0x3C, 19, false},
        {0x3D, 20, false},
        {0x40, 3, true},
    };
    cd.loops = {
        {4, 181088u, 3114112u, Join::Cut, 0},
        {5, 705600u, 981824u, Join::Copy, -2},
        {6, 5402272u, 7695424u, Join::Match, 0},
        {7, 4035168u, 7717472u, Join::Match, 0},
        {8, 509024u, 4239040u, Join::Cut, 0},
        {9, 2966272u, 5871040u, Join::Cut, 0},
        {10, 2671072u, 5207776u, Join::Cut, 0},
        {11, 3274432u, 7761600u, Join::Match, 0},
        {12, 4487200u, 7750560u, Join::Match, 0},
        {13, 4443104u, 7651328u, Join::Match, 0},
        {14, 132320u, 1592672u, Join::Copy, -10},
        {15, 3616224u, 7541088u, Join::Match, 0},
        {16, 1444448u, 6088992u, Join::Cut, 0},
        {17, 566848u, 3737280u, Join::Cut, 0},
        {19, 2237600u, 4193376u, Join::Cut, 0},
        {20, 970208u, 2914080u, Join::Copy, 12},
        {21, 474080u, 1521440u, Join::Match, 0},
        {24, 444992u, 1107072u, Join::Cut, 0},
    };
    cd.volume = 86;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
