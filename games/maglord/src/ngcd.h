// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Magician Lord: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. 9 songs the cartridge
// repeats are played once on the CD, long enough for a fight or a screen; here they repeat. Command 15: no track, the
// board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Magician Lord (Japan) (En,Ja)";
    cd.tracks = {
        {2, 3943128u, 0x9fc85fafu},
        {3, 882000u, 0x2224f8d4u},
        {4, 2804760u, 0xdb26dd90u},
        {5, 882588u, 0x1a86e632u},
        {6, 617400u, 0x7086d849u},
        {7, 529200u, 0xfd161980u},
        {8, 7805700u, 0xe0d2a1c8u},
        {9, 10001880u, 0xe648f61cu},
        {10, 8573628u, 0xae98138fu},
        {11, 8784720u, 0x4b4ea70fu},
        {12, 7488180u, 0xe72c7b13u},
        {13, 4312980u, 0xf9e52112u},
        {14, 8043840u, 0xaf7016b8u},
        {15, 8202600u, 0xf8499f6bu},
        {25, 3095820u, 0xe3361fbcu},
        {26, 9367428u, 0xcb1016deu},
    };
    cd.songs = {
        {0x04, 6, false},
        {0x05, 11, false},
        {0x06, 3, false},
        {0x07, 5, true},
        {0x08, 12, false},
        {0x10, 8, false},
        {0x11, 14, false},
        {0x12, 9, false},
        {0x13, 2, false},
        {0x14, 7, false},
        {0x16, 13, false},
        {0x18, 26, false},
        {0x19, 4, false},
        {0x1A, 25, false},
        {0x1B, 15, false},
        {0x1C, 10, false},
    };
    cd.volume = 149;
    return cd;
}

} // namespace neogecomp
