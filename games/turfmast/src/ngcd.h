// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Turf Masters: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's 68000 program asks for tracks by number from many places, with no table by music
// command. Each command's song, recorded from the board, was matched with the disc's tracks by its notes, and with
// the program's own lists of tracks where it has them. A looped track plays to its end and starts again, as on the
// CD. Commands 26, 28, 2B, 2C, 2D, 2E, 2F, 30, 31, 33, 34, 35: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Big Tournament Golf ~ Neo Turf Masters (Japan) (En,Ja)";
    cd.tracks = {
        {6, 3204600u, 0xfd4cb6cfu},
        {7, 5830020u, 0x36cdaaccu},
        {8, 14089068u, 0x4cb46c33u},
        {10, 14050260u, 0xd780b384u},
        {12, 14024388u, 0x397d0cfcu},
        {14, 14024388u, 0x5f546e59u},
        {16, 8732976u, 0x880cb55eu},
        {19, 8772372u, 0x13d99e7eu},
    };
    cd.songs = {
        {0x22, 8, false},
        {0x23, 10, false},
        {0x24, 12, false},
        {0x25, 14, false},
        {0x27, 7, false},
        {0x29, 6, false},
        {0x2A, 16, false},
        {0x32, 19, false},
    };
    cd.volume = 120;
    return cd;
}

} // namespace neogecomp
