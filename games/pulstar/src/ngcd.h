// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pulstar: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc (NG+ has no table for this game): the CD's program (MAIN.PRG) sends a music command, 80 up,
// not to the sound program but through a table at 222E, two bytes a command, to the BIOS's CD player: 00 (looped) or 01
// and 05 (once), and the track. The CD plays a looped track to its end and starts it again; none goes back to an
// earlier part of itself to the sample, so there are no loops here. Track 21 is track 2 again, and no command plays it.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Pulstar (Japan) (En,Ja)";
    cd.tracks = {
        {2, 8467788u, 0x63362416u},
        {3, 9956016u, 0x27907ed1u},
        {4, 8377236u, 0x9afe53d7u},
        {5, 6890772u, 0x6e1dc9feu},
        {6, 8057952u, 0x1a5724ceu},
        {7, 7147140u, 0x5bfe5571u},
        {8, 6507984u, 0x37de5cd6u},
        {9, 13234116u, 0x07ea7b12u},
        {10, 8741796u, 0x2addc891u},
        {11, 12246864u, 0xd009d7a1u},
        {12, 6303360u, 0x600716b3u},
        {13, 11380740u, 0xcd572b3au},
        {15, 4342380u, 0xca1092e6u},
        {16, 526260u, 0xea9883b7u},
        {17, 533904u, 0x8e3648d0u},
        {18, 1929816u, 0x1322f25eu},
        {19, 3169320u, 0x734f4610u},
        {20, 176988u, 0x943e8313u},
    };
    cd.songs = {
        {0x80, 2, false},
        {0x81, 4, false},
        {0x82, 8, false},
        {0x83, 5, false},
        {0x84, 6, false},
        {0x85, 3, false},
        {0x86, 7, false},
        {0x87, 9, false},
        {0x88, 18, true},
        {0x89, 20, true},
        {0x8A, 15, false},
        {0x8B, 16, true},
        {0x8C, 11, false},
        {0x8D, 12, false},
        {0x8E, 13, false},
        {0x8F, 19, true},
        {0x90, 17, true},
        {0x91, 10, false},
    };
    cd.volume = 50;
    return cd;
}

} // namespace neogecomp
