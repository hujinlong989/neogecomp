// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Thrash Rally: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's 68000 program asks for tracks by number from many places, with no table by music
// command. Each command's song, recorded from the board, was matched with the disc's tracks by its notes, and with
// the program's own lists of tracks where it has them. A looped track plays to its end and starts again, as on the
// CD. Tracks 4, 10, 12 are the cartridge's own music recorded, so they are left to the board. Commands 18, 19, 1A,
// 1F, 20, 21, 22, 23: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Rally Chase (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1234800u, 0xf6c6a922u},
        {3, 3095820u, 0x942a4a7cu},
        {5, 573300u, 0xa96310a1u},
        {6, 2963520u, 0x28036b54u},
        {7, 617400u, 0x2a793d2fu},
        {8, 1014300u, 0xc3d7eaa0u},
        {9, 662088u, 0x789f0f5bu},
        {11, 10425240u, 0x254eb730u},
        {13, 8864100u, 0xf8bba723u},
        {14, 9790200u, 0x44ce5274u},
        {15, 8837640u, 0x68ec2036u},
        {16, 7867440u, 0x50687635u},
    };
    cd.songs = {
        {0x04, 11, false},
        {0x08, 3, false},
        {0x0A, 9, true},
        {0x0B, 8, true},
        {0x0C, 15, false},
        {0x0D, 5, true},
        {0x0E, 16, false},
        {0x0F, 2, true},
        {0x10, 13, false},
        {0x11, 14, false},
        {0x13, 7, true},
        {0x14, 6, false},
    };
    cd.volume = 47;
    return cd;
}

} // namespace neogecomp
