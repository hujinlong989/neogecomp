// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Combat: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. The CD plays a looped track to its end and starts it again. One goes back to an
// earlier part before the end, to the sample, and loops there (`loops`); the others start again, as on the CD. Tracks
// 3, 12, 23, 25 are the cartridge's own music recorded, so they are left to the board. One song the cartridge repeats
// is played once on the CD, long enough for a fight or a screen; here it repeats.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Ninja Combat (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1235388u, 0x06ebb863u},
        {4, 1896888u, 0x7f1aa9d8u},
        {5, 662088u, 0xc6652b24u},
        {6, 5847660u, 0xc1e0adfbu},
        {7, 4207728u, 0x069ac98cu},
        {8, 4418820u, 0xe4c38c05u},
        {9, 4498200u, 0xf72b5b70u},
        {10, 4101300u, 0xf6bfb88eu},
        {13, 1103088u, 0xf2e47a07u},
        {14, 613284u, 0xac51dac8u},
        {15, 1720488u, 0xba251fc7u},
        {16, 8758260u, 0xe6acdbacu},
        {17, 9813132u, 0xc55bc6cau},
        {18, 10796268u, 0xaf3cf9b3u},
        {19, 8864100u, 0xdac2c571u},
        {20, 11192580u, 0x8221d20fu},
        {21, 9684948u, 0xf5ed1b59u},
        {22, 10636920u, 0x609a821cu},
        {24, 8467200u, 0xfada6cd1u},
        {26, 7523460u, 0x7af903fdu},
    };
    cd.songs = {
        {0x04, 19, false},
        {0x05, 2, true},
        {0x06, 16, false},
        {0x07, 17, false},
        {0x08, 18, false},
        {0x09, 6, false},
        {0x0A, 6, false},
        {0x0B, 22, false},
        {0x0C, 26, false},
        {0x0D, 20, false},
        {0x0E, 5, true},
        {0x0F, 13, true},
        {0x10, 14, true},
        {0x11, 7, false},
        {0x12, 8, false},
        {0x13, 21, false},
        {0x14, 4, false},
        {0x15, 10, false},
        {0x17, 15, true},
        {0x1A, 9, false},
        {0x1B, 24, false},
    };
    cd.loops = {
        {24, 814463u, 7761600u, Join::Copy, 0},
    };
    cd.volume = 48;
    return cd;
}

} // namespace neogecomp
