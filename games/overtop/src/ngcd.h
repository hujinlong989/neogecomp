// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Over Top: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. Track 15 is the
// cartridge's own music recorded, so it is left to the board. One song the cartridge repeats is played once on the
// CD, long enough for a fight or a screen; here it repeats. Commands 09, 10, 11: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "OverTop (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1624056u, 0x24161a43u},
        {3, 8608320u, 0xe651437eu},
        {4, 15053976u, 0xbe911859u},
        {5, 15343272u, 0x26bdeffau},
        {6, 14800548u, 0x69e4861au},
        {7, 15070440u, 0xf15c3996u},
        {8, 683256u, 0x7564a22fu},
        {9, 8467200u, 0x3ff75467u},
        {10, 1045464u, 0x652a374au},
        {11, 825552u, 0x34c40562u},
        {12, 5808264u, 0xc7dad2c2u},
        {13, 15145116u, 0xed8ee6e5u},
        {14, 15135708u, 0xf2a3ff77u},
    };
    cd.songs = {
        {0x04, 7, false},
        {0x05, 5, false},
        {0x06, 13, false},
        {0x07, 6, false},
        {0x0A, 14, false},
        {0x0C, 12, false},
        {0x0D, 8, true},
        {0x20, 4, false},
        {0x30, 3, false},
        {0x31, 10, true},
        {0x32, 11, true},
        {0x33, 2, true},
        {0x34, 9, false},
    };
    cd.volume = 64;
    return cd;
}

} // namespace neogecomp
