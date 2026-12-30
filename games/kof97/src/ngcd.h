// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters '97: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program keeps the cartridge's table of command
// types, with a type of its own for a command that plays a track, and two bytes a command after it: how (looped or
// once) and the track. The CD plays a looped track to its end and starts it again. 6 go back to an earlier part
// before the end, to the sample, and loop there (`loops`); the others start again, as on the CD. Tracks 8, 10, 43 are
// the cartridge's own music recorded, so they are left to the board. One song the cartridge repeats is played once on
// the CD, long enough for a fight or a screen; here it repeats. Commands 25, 2C, 2D, 2E, 2F, 37, 38, 3A: no track,
// the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "King of Fighters '97, The (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1768704u, 0x1afa2f1cu},
        {3, 1269492u, 0x0895faedu},
        {4, 1385328u, 0x2929e3b1u},
        {5, 3996048u, 0xa50e58e8u},
        {6, 3677940u, 0xc8b8f53eu},
        {7, 3652068u, 0xcc186458u},
        {9, 3778488u, 0x0dceee86u},
        {11, 4930380u, 0x15f2938cu},
        {13, 5106780u, 0x982c51e6u},
        {15, 5053860u, 0x3f8116e3u},
        {18, 670908u, 0xc7f43217u},
        {19, 5053860u, 0x5301ef5du},
        {21, 5186748u, 0x1e6996e6u},
        {23, 5080320u, 0x8e0295d1u},
        {25, 5080320u, 0x6ac98f62u},
        {27, 5080908u, 0xe556b685u},
        {29, 5080320u, 0x67b5e335u},
        {31, 5033280u, 0xd9aef0c8u},
        {33, 4731048u, 0x254cbbe8u},
        {34, 4844532u, 0x34bfb5deu},
        {36, 3498012u, 0xf1583a20u},
        {37, 4921560u, 0x3a1d8ca5u},
        {39, 5640684u, 0x34d9d512u},
        {40, 4831596u, 0x24d1db94u},
        {41, 2119152u, 0x71b47437u},
        {42, 3522708u, 0x26f01598u},
        {44, 1581132u, 0x94133ac2u},
        {45, 6403320u, 0x204f553eu},
        {46, 2366112u, 0xcbda5a73u},
    };
    cd.songs = {
        {0x21, 46, true},
        {0x22, 18, true},
        {0x23, 4, false},
        {0x24, 3, false},
        {0x26, 2, false},
        {0x27, 33, false},
        {0x28, 36, false},
        {0x29, 39, false},
        {0x2A, 40, false},
        {0x2B, 42, false},
        {0x30, 5, false},
        {0x31, 6, false},
        {0x32, 7, false},
        {0x34, 9, false},
        {0x39, 44, true},
        {0x40, 11, false},
        {0x41, 13, false},
        {0x42, 15, false},
        {0x43, 19, false},
        {0x44, 21, false},
        {0x45, 23, false},
        {0x46, 25, false},
        {0x47, 27, false},
        {0x48, 29, false},
        {0x49, 31, false},
        {0x4A, 34, false},
        {0x4B, 37, false},
        {0x4C, 45, false},
        {0x50, 41, false},
        {0x51, 33, false},
    };
    cd.loops = {
        {5, 1009449u, 3263400u, Join::Copy, 0},
        {9, 1633273u, 3042900u, Join::Copy, 0},
        {23, 783056u, 4410000u, Join::Copy, 0},
        {34, 618688u, 4189500u, Join::Copy, 0},
        {39, 705472u, 4939200u, Join::Copy, 0},
        {40, 523308u, 3131100u, Join::Copy, 0},
    };
    cd.volume = 92;
    return cd;
}

} // namespace neogecomp
