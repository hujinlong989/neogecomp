// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Power Spikes II: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's 68000 program has a table with the track of each music command and how it is played
// (looped or once). A looped track plays to its end and starts again, as on the CD. One song the cartridge repeats is
// played once on the CD, long enough for a fight or a screen; here it repeats. Commands 20, 3B, 3C, 3D, 3E, 3F: no
// track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Power Spikes II (Japan) (En,Ja)";
    cd.tracks = {
        {2, 408660u, 0xbececd78u},
        {3, 1448244u, 0xf4f0c108u},
        {4, 2573088u, 0x12df27b8u},
        {5, 519792u, 0x9fadd1bfu},
        {6, 677964u, 0xab471a27u},
        {7, 11583012u, 0x81224b0cu},
        {8, 11230800u, 0x57c71891u},
        {9, 11243736u, 0x911ac39du},
        {10, 581532u, 0xa7d28d58u},
        {11, 2566620u, 0x39f10e42u},
        {12, 1717548u, 0x505d0e1fu},
        {13, 603876u, 0xa0bf49d2u},
        {14, 10895052u, 0x7e1c5997u},
        {15, 11221980u, 0x7c8acff6u},
        {16, 11084976u, 0x79c2f4e1u},
        {17, 628572u, 0xdfcd4f5au},
        {18, 2369640u, 0x32f6102cu},
        {19, 1778112u, 0xbb902085u},
        {20, 612108u, 0xda4a8354u},
        {21, 12101628u, 0x6938e1f8u},
        {22, 11209044u, 0xd5918d70u},
        {23, 11435424u, 0xe449a030u},
        {24, 553896u, 0x4f45cc54u},
        {25, 2500764u, 0x50e685d9u},
        {26, 2647764u, 0x388f23aeu},
        {27, 3637368u, 0x5f292a45u},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x22, 3, true},
        {0x23, 4, false},
        {0x24, 5, true},
        {0x25, 6, true},
        {0x26, 13, true},
        {0x27, 20, true},
        {0x28, 10, true},
        {0x29, 17, true},
        {0x2A, 24, true},
        {0x2B, 11, false},
        {0x2C, 18, false},
        {0x2D, 25, false},
        {0x2E, 7, false},
        {0x2F, 14, false},
        {0x30, 21, false},
        {0x31, 8, false},
        {0x32, 15, false},
        {0x33, 22, false},
        {0x34, 9, false},
        {0x35, 16, false},
        {0x36, 23, false},
        {0x37, 12, false},
        {0x38, 19, false},
        {0x39, 26, false},
        {0x3A, 27, false},
    };
    cd.volume = 34;
    return cd;
}

} // namespace neogecomp
