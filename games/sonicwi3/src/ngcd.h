// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aero Fighters 3: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's 68000 program asks for tracks by number from many places, with no table by music
// command. Each command's song, recorded from the board, was matched with the disc's tracks by its notes, and with
// the program's own lists of tracks where it has them. The CD plays a looped track to its end and starts it again. 4
// go back to an earlier part before the end, to the sample, and loop there (`loops`); the others start again, as on
// the CD. Tracks 11, 16, 18, 19, 21 are the cartridge's own music recorded, so they are left to the board. Commands
// 20, 23, 37: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Sonic Wings 3 ~ Aero Fighters 3 (Japan) (En,Ja)";
    cd.tracks = {
        {3, 5536020u, 0x1755a54du},
        {4, 2469600u, 0x5bcf95d4u},
        {5, 4559940u, 0x05a18786u},
        {6, 5908224u, 0x4e058cc1u},
        {7, 5765928u, 0x7601714du},
        {8, 4659900u, 0x7f01d99bu},
        {9, 5850012u, 0xba5ccbcfu},
        {10, 6308652u, 0xdd340383u},
        {12, 6156948u, 0x87dce033u},
        {13, 5548368u, 0xf26d5de8u},
        {14, 4781028u, 0x34fdd150u},
        {15, 5659500u, 0xa4f4e9e4u},
        {17, 6503280u, 0x2ac9da7bu},
        {20, 6055812u, 0x6418f7fcu},
        {22, 5982312u, 0x00ae7a00u},
    };
    cd.songs = {
        {0x21, 3, false},
        {0x22, 4, false},
        {0x24, 5, false},
        {0x25, 6, false},
        {0x26, 7, false},
        {0x27, 8, false},
        {0x28, 9, false},
        {0x29, 10, false},
        {0x2B, 17, false},
        {0x2C, 13, false},
        {0x2D, 14, false},
        {0x2E, 15, false},
        {0x30, 12, false},
        {0x33, 20, false},
        {0x34, 20, false},
        {0x36, 22, false},
        {0x38, 3, false},
        {0x39, 3, true},
    };
    cd.loops = {
        {3, 2554059u, 4895100u, Join::Copy, 0},
        {6, 156124u, 5247900u, Join::Copy, 0},
        {7, 2950952u, 5292000u, Join::Copy, 0},
        {12, 3067190u, 5115600u, Join::Copy, 0},
    };
    cd.volume = 96;
    return cd;
}

} // namespace neogecomp
