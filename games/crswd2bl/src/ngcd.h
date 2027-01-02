// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Crossed Swords II: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program has four bytes a music command, the track and how it is played
// (80, 84: looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. Commands 18,
// 1E, 1F, 23: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Crossed Swords II (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1464120u, 0xaf661df6u},
        {3, 8429568u, 0x2e6362ccu},
        {4, 8407812u, 0x795e42bau},
        {5, 8426040u, 0xe60489b4u},
        {6, 8408400u, 0x7d5b1dc4u},
        {7, 8528352u, 0x8ba52ce8u},
        {8, 8446032u, 0x7bbb6251u},
        {9, 8366064u, 0xd32584dfu},
        {10, 8434272u, 0xafa9a8a1u},
        {11, 1766940u, 0xb578490fu},
        {12, 822024u, 0xdf6af8a2u},
        {13, 1811040u, 0xa2a99ed4u},
        {14, 994308u, 0x5737572bu},
        {15, 8391348u, 0x0b05dd04u},
        {16, 8399580u, 0x24404ddau},
        {17, 8444856u, 0xb19b9373u},
        {18, 1106028u, 0x81b7f7abu},
        {20, 6183996u, 0x02d27ca6u},
        {21, 1750476u, 0x5829b847u},
        {22, 13716276u, 0x9d2df31bu},
    };
    cd.songs = {
        {0x04, 16, false},
        {0x05, 21, true},
        {0x06, 20, false},
        {0x07, 4, false},
        {0x08, 8, false},
        {0x09, 6, false},
        {0x0A, 9, false},
        {0x0B, 2, true},
        {0x0C, 11, false},
        {0x0D, 17, false},
        {0x0E, 15, false},
        {0x0F, 5, false},
        {0x10, 10, false},
        {0x11, 18, false},
        {0x12, 6, false},
        {0x13, 16, false},
        {0x14, 7, false},
        {0x16, 12, true},
        {0x17, 13, false},
        {0x19, 22, false},
        {0x1A, 14, true},
        {0x1B, 4, false},
        {0x1C, 4, false},
        {0x1D, 3, false},
    };
    cd.volume = 54;
    return cd;
}

} // namespace neogecomp
