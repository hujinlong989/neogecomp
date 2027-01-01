// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// 2020 Super Baseball: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its
// own for a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD
// plays a looped track to its end and starts it again. 3 go back to an earlier part before the end, to the sample,
// and loop there (`loops`); the others start again, as on the CD. Tracks 4, 7, 9, 17, 19, 20, 21, 22, 26, 30, 31, 32,
// 33, 37, 38 are the cartridge's own music recorded, so they are left to the board. Commands 26, 29, 3F, 5F: no
// track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "2020 Super Baseball (Japan) (En,Ja)";
    cd.tracks = {
        {2, 9510312u, 0x44067a70u},
        {3, 849072u, 0x625f4959u},
        {5, 1205988u, 0xb3fd1f3fu},
        {6, 2585436u, 0xc5bcc0cau},
        {8, 1952160u, 0xbb3c4534u},
        {10, 11257848u, 0xcf72db57u},
        {11, 707952u, 0x209b7f3cu},
        {12, 940800u, 0xfac32201u},
        {13, 734412u, 0x3c0a1588u},
        {14, 669144u, 0xf751c9fdu},
        {15, 677376u, 0xd552144cu},
        {16, 856128u, 0xf16ef14du},
        {18, 630336u, 0x7604abb1u},
        {23, 1896888u, 0xc4168a0eu},
        {24, 952560u, 0x8013f896u},
        {25, 1896888u, 0xdd43254cu},
        {27, 620340u, 0x92ec7c4eu},
        {28, 601524u, 0xe472c976u},
        {29, 579768u, 0xfcdd4f31u},
        {34, 697368u, 0xd00205d6u},
        {35, 691488u, 0xb4d9c5d2u},
        {36, 687960u, 0xec85bbe1u},
        {39, 2370228u, 0x888d507eu},
        {40, 830256u, 0xe61bc497u},
    };
    cd.songs = {
        {0x27, 14, true},
        {0x28, 27, true},
        {0x2B, 13, true},
        {0x2C, 28, true},
        {0x2D, 10, false},
        {0x2E, 5, true},
        {0x2F, 3, true},
        {0x30, 8, false},
        {0x31, 29, true},
        {0x32, 15, true},
        {0x33, 16, true},
        {0x35, 18, true},
        {0x3B, 23, true},
        {0x3C, 24, true},
        {0x3D, 25, true},
        {0x46, 2, false},
        {0x48, 11, true},
        {0x49, 12, true},
        {0x4A, 6, false},
        {0x52, 34, true},
        {0x53, 35, true},
        {0x54, 36, true},
        {0x57, 39, false},
        {0x58, 40, true},
    };
    cd.loops = {
        {2, 2181653u, 8511300u, Join::Copy, 0},
        {8, 140799u, 1234800u, Join::Copy, 0},
        {39, 425567u, 1675800u, Join::Copy, 0},
    };
    cd.volume = 95;
    return cd;
}

} // namespace neogecomp
