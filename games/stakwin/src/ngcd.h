// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Stakes Winner: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for
// a command that plays a track, and two bytes a command after it: how (looped or once) and the track. A looped track
// plays to its end and starts again, as on the CD. One song the cartridge repeats is played once on the CD, long
// enough for a fight or a screen; here it repeats. Commands 23, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Stakes Winner - GI Kanzen Seiha e no Michi (Japan)";
    cd.tracks = {
        {2, 2377284u, 0x67b4dbd3u},
        {3, 992544u, 0x04be034eu},
        {4, 1041348u, 0x0392d9abu},
        {5, 979608u, 0x47edb59bu},
        {6, 5635980u, 0x71195342u},
        {7, 3191076u, 0x5df6f69cu},
        {8, 4641672u, 0x2adcccbau},
        {9, 989604u, 0x2da232ddu},
        {10, 1027824u, 0x16a5e749u},
        {11, 838488u, 0xd0f8cadcu},
        {12, 2648940u, 0x0155eec1u},
        {13, 4773972u, 0xb1d3c344u},
        {14, 4046616u, 0xc1481e02u},
        {15, 7100688u, 0x9e9fda9du},
        {17, 5170284u, 0x7733258fu},
        {18, 6154008u, 0x03a1e5afu},
        {19, 4059552u, 0xb04eeaa3u},
        {20, 3869628u, 0x63ffc019u},
        {24, 10742760u, 0x13e41845u},
        {25, 1471176u, 0xbe141b6eu},
        {26, 1255968u, 0x2c679a81u},
    };
    cd.songs = {
        {0x21, 6, false},
        {0x22, 8, false},
        {0x24, 7, false},
        {0x25, 3, true},
        {0x26, 4, true},
        {0x27, 5, true},
        {0x28, 9, true},
        {0x29, 10, true},
        {0x2A, 11, true},
        {0x2B, 17, false},
        {0x2C, 12, false},
        {0x2D, 13, false},
        {0x2E, 14, false},
        {0x2F, 15, false},
        {0x30, 19, false},
        {0x31, 2, false},
        {0x32, 18, false},
        {0x33, 26, false},
        {0x34, 25, false},
        {0x35, 24, false},
        {0x36, 20, false},
    };
    cd.volume = 74;
    return cd;
}

} // namespace neogecomp
