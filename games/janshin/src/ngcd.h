// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Janshin Densetsu: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's 68000 program has a table with the track of each music command and how it is
// played (looped or once). The CD plays a looped track to its end and starts it again. 6 go back to an earlier part
// before the end, to the sample, and loop there (`loops`); the others start again, as on the CD. Tracks 3, 6, 10, 14,
// 17, 18, 19, 21, 26, 28, 29, 32 are the cartridge's own music recorded, so they are left to the board. Commands 23,
// 24, 2D, 2F, 31, 35, 3C, 3D, 3E, 3F, 46, 4A, 4C, 52, 57, 58, 59, 5A, 5B, 5C, 5D, 5E, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Janshin Densetsu - Quest of Jongmaster (Japan)";
    cd.tracks = {
        {4, 6218688u, 0x6ad407f1u},
        {5, 2237340u, 0xe3173673u},
        {7, 9702000u, 0x08ad8ae8u},
        {8, 8379000u, 0xb009f928u},
        {9, 3572688u, 0x9cc26a03u},
        {11, 3588564u, 0xfdecbf6au},
        {12, 2454312u, 0xccdb29d3u},
        {13, 3854340u, 0x222a191bu},
        {15, 4686948u, 0x102ad935u},
        {16, 4235364u, 0x334b3191u},
        {20, 3118164u, 0x0eb7b4cbu},
        {22, 3749088u, 0x783d358au},
        {23, 4057788u, 0x51d8a98au},
        {25, 4317684u, 0xcaf7ae11u},
        {27, 3802008u, 0x2e5ff905u},
        {30, 3580920u, 0xf8216501u},
        {31, 762636u, 0xfc6405ebu},
        {33, 1372392u, 0x25892822u},
        {34, 705600u, 0x91d0dcf3u},
        {35, 5777100u, 0x7c31601du},
        {36, 770280u, 0xe354b9ffu},
    };
    cd.songs = {
        {0x43, 33, false},
        {0x29, 36, false},
        {0x48, 4, false},
        {0x50, 35, false},
        {0x37, 13, false},
        {0x27, 22, false},
        {0x4D, 20, false},
        {0x3B, 15, false},
        {0x49, 16, false},
        {0x30, 23, false},
        {0x38, 25, false},
        {0x4B, 20, false},
        {0x45, 27, false},
        {0x28, 31, false},
        {0x44, 30, false},
        {0x3A, 12, false},
        {0x41, 12, false},
        {0x4F, 5, false},
        {0x34, 7, false},
        {0x33, 8, false},
        {0x36, 9, false},
        {0x4E, 11, false},
        {0x26, 34, false},
    };
    cd.loops = {
        {12, 311238u, 1719900u, Join::Copy, 0},
        {13, 1061438u, 2646000u, Join::Copy, 0},
        {15, 447316u, 3395700u, Join::Copy, 0},
        {22, 1585816u, 2601900u, Join::Copy, 0},
        {23, 938671u, 3439800u, Join::Copy, 0},
        {27, 1429493u, 2601900u, Join::Copy, 0},
    };
    cd.volume = 95;
    return cd;
}

} // namespace neogecomp
