// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Karnov's Revenge: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's 68000 program asks for tracks by number from many places, with no table by music
// command. Each command's song, recorded from the board, was matched with the disc's tracks by its notes, and with
// the program's own lists of tracks where it has them. A looped track plays to its end and starts again, as on the
// CD. Commands 17, 18, 19, 1A, 1B, 1C, 1D, 1E, 1F, 20, 21, 22, 23, 31: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Fighter's History Dynamite ~ Karnov's Revenge (World) (En,Ja)";
    cd.tracks = {
        {2, 2072700u, 0x40f0fc2bu},
        {3, 1146600u, 0x01dd3550u},
        {4, 10008348u, 0x5708a4a9u},
        {5, 9973656u, 0xe355f208u},
        {6, 10012464u, 0x76632cbbu},
        {7, 9980712u, 0x44cc1608u},
        {8, 9942492u, 0x842a2723u},
        {9, 9998352u, 0xc291a64bu},
        {10, 9990120u, 0xa957d49cu},
        {11, 2182656u, 0x87894a31u},
        {12, 779100u, 0xeb45bc00u},
        {13, 1243032u, 0xf78a1ae5u},
        {14, 766164u, 0x789fd3cdu},
        {15, 698544u, 0x10412154u},
        {16, 9949548u, 0x5fadd182u},
        {17, 9897804u, 0x959bb357u},
        {18, 9896628u, 0x52756a8fu},
        {19, 9909564u, 0x2eac4c7fu},
        {20, 9992472u, 0x8751eb65u},
        {21, 9903096u, 0x08960cecu},
        {22, 2514288u, 0xdc3e2aeeu},
        {23, 1559964u, 0xd504b0f5u},
        {24, 2495472u, 0xb05aba29u},
        {25, 1852788u, 0x7d1a97e1u},
        {26, 1515864u, 0x7bf05e51u},
        {27, 2379048u, 0x1eda3603u},
        {28, 2449608u, 0x577e3234u},
        {30, 3600324u, 0xe4a38291u},
        {32, 1510572u, 0x75f8e856u},
        {33, 1574664u, 0x5dc5f20bu},
        {34, 2379636u, 0x9d2bcf8eu},
        {35, 1590540u, 0x1a822073u},
        {36, 1674036u, 0xddae14e4u},
        {37, 1600536u, 0x70f1b8a8u},
    };
    cd.songs = {
        {0x02, 3, true},
        {0x03, 11, false},
        {0x04, 12, true},
        {0x05, 13, false},
        {0x06, 14, true},
        {0x07, 15, true},
        {0x09, 30, false},
        {0x0A, 4, false},
        {0x0B, 5, false},
        {0x0C, 6, false},
        {0x0D, 7, false},
        {0x0E, 8, false},
        {0x0F, 9, false},
        {0x10, 10, false},
        {0x11, 16, false},
        {0x12, 17, false},
        {0x13, 18, false},
        {0x14, 19, false},
        {0x15, 20, false},
        {0x16, 21, false},
        {0x24, 22, false},
        {0x25, 23, false},
        {0x26, 24, false},
        {0x27, 25, false},
        {0x28, 26, false},
        {0x29, 27, false},
        {0x2A, 28, false},
        {0x2B, 32, false},
        {0x2C, 33, false},
        {0x2D, 34, false},
        {0x2E, 35, false},
        {0x2F, 36, false},
        {0x30, 37, false},
        {0x32, 2, true},
    };
    cd.volume = 200;
    return cd;
}

} // namespace neogecomp
