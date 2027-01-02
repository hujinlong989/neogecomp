// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pleasure Goal: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for
// a command that plays a track, and two bytes a command after it: how (looped or once) and the track. A looped track
// plays to its end and starts again, as on the CD. 4 songs the cartridge repeats are played once on the CD, long
// enough for a fight or a screen; here they repeat. Command 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Futsal - 5 on 5 Mini Soccer ~ PleasureGoal - 5 on 5 Mini Soccer (Japan) (En,Ja)";
    cd.tracks = {
        {2, 9015804u, 0x25415644u},
        {3, 1028412u, 0x457514a5u},
        {4, 8714160u, 0x029d1931u},
        {5, 9016392u, 0x0e67fc28u},
        {7, 8739444u, 0x3239a038u},
        {8, 10446996u, 0x848d97d1u},
        {10, 10141236u, 0x52fa8be7u},
        {11, 9154572u, 0x6c02154du},
        {13, 8892912u, 0x3907ea5au},
        {14, 9810780u, 0x7fd52ac3u},
        {16, 9547356u, 0xb2b9522eu},
        {17, 10779216u, 0xa686e9fau},
        {19, 7188888u, 0x6f96965cu},
        {20, 9765504u, 0xda852228u},
        {22, 6595596u, 0x3b900be2u},
        {23, 766752u, 0x63fb779du},
        {24, 2240868u, 0x4aff7d26u},
        {25, 3849048u, 0xf031bd8du},
        {26, 3933132u, 0x9d1dedb1u},
        {27, 2264388u, 0x8fdc7f9eu},
        {28, 669144u, 0x2a481871u},
        {29, 3039372u, 0xa0b78fcdu},
        {30, 4999176u, 0xa890b408u},
        {31, 2091516u, 0x07ca182du},
        {32, 2190888u, 0xea4d9b4eu},
        {33, 2620716u, 0xb669519cu},
        {34, 798504u, 0x7f5475dau},
    };
    cd.songs = {
        {0x22, 4, false},
        {0x23, 7, false},
        {0x24, 10, false},
        {0x25, 13, false},
        {0x26, 16, false},
        {0x27, 22, false},
        {0x28, 3, true},
        {0x29, 23, true},
        {0x2A, 32, false},
        {0x2B, 26, false},
        {0x2C, 27, false},
        {0x2D, 28, true},
        {0x2E, 25, false},
        {0x2F, 29, false},
        {0x30, 24, false},
        {0x31, 30, false},
        {0x32, 31, true},
        {0x33, 33, false},
        {0x34, 19, false},
        {0x52, 2, false},
        {0x53, 5, false},
        {0x54, 8, false},
        {0x55, 11, false},
        {0x56, 14, false},
        {0x57, 20, false},
        {0x58, 17, false},
        {0x5D, 34, true},
    };
    cd.volume = 88;
    return cd;
}

} // namespace neogecomp
