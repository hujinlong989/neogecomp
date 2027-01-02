// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Last Blade: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for
// a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD plays a
// looped track to its end and starts it again. 5 go back to an earlier part before the end, to the sample, and loop
// there (`loops`); the others start again, as on the CD. Tracks 10, 12, 21 are the cartridge's own music recorded, so
// they are left to the board. Commands 35, 36, 3E, 40, 43: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Bakumatsu Roman - Gekka no Kenshi ~ The Last Blade (Japan) (En,Ja,Es,Pt)";
    cd.tracks = {
        {2, 2258508u, 0xc22ca503u},
        {3, 726768u, 0x31e3d685u},
        {4, 976080u, 0x180f0b38u},
        {5, 571536u, 0x2b5d4649u},
        {6, 970200u, 0x7bc639f3u},
        {7, 706188u, 0x6e8d44d3u},
        {9, 5733588u, 0x847f4c1bu},
        {11, 5733000u, 0xadbd54b6u},
        {13, 5733588u, 0x42ca10edu},
        {14, 5733588u, 0xbdcd8dd9u},
        {15, 1764588u, 0x01f60ae6u},
        {16, 5733588u, 0xa0d70e87u},
        {17, 5733588u, 0xe6e5d996u},
        {18, 5733588u, 0x89934fd7u},
        {19, 5733588u, 0x14c99640u},
        {20, 5734176u, 0x59a3c2d6u},
        {22, 5733588u, 0x8f4e0de0u},
        {23, 6174588u, 0xef8cc3fcu},
        {24, 6174588u, 0xef9e16e2u},
        {25, 6174588u, 0x18c771b7u},
        {26, 6174588u, 0xef4d0ea0u},
        {27, 2972928u, 0xca47d85du},
        {28, 6174588u, 0x566b622eu},
        {29, 1985088u, 0x3d796e17u},
        {30, 6266316u, 0x53050a9cu},
        {32, 6174588u, 0x35aa6c3cu},
        {33, 1323588u, 0x93befa28u},
        {34, 754404u, 0x3d43fa9au},
        {37, 1835736u, 0xcac220e6u},
        {38, 3990756u, 0x7046055fu},
        {39, 3528588u, 0x8faf4a3eu},
        {40, 7738668u, 0xbb31c0dfu},
        {41, 7796880u, 0x1477e8ffu},
    };
    cd.songs = {
        {0x21, 9, false},
        {0x23, 11, false},
        {0x25, 13, false},
        {0x26, 14, false},
        {0x27, 16, false},
        {0x28, 17, false},
        {0x29, 19, false},
        {0x2A, 20, false},
        {0x2B, 18, false},
        {0x2D, 22, false},
        {0x2E, 28, false},
        {0x2F, 30, false},
        {0x30, 32, false},
        {0x31, 23, false},
        {0x32, 24, false},
        {0x33, 25, false},
        {0x34, 38, true},
        {0x37, 3, true},
        {0x38, 2, false},
        {0x39, 5, true},
        {0x3A, 4, true},
        {0x3B, 39, false},
        {0x3C, 40, false},
        {0x3D, 41, false},
        {0x3F, 7, true},
        {0x41, 6, true},
        {0x42, 37, true},
        {0x44, 27, false},
        {0x45, 15, false},
        {0x46, 26, false},
        {0x47, 29, false},
        {0x50, 33, false},
        {0x53, 34, true},
    };
    cd.loops = {
        {11, 1662822u, 4454100u, Join::Copy, 0},
        {23, 406275u, 5247900u, Join::Copy, 0},
        {26, 488358u, 4762800u, Join::Copy, 0},
        {30, 476346u, 5380200u, Join::Copy, 0},
        {32, 1472399u, 4365900u, Join::Copy, 0},
    };
    cd.volume = 112;
    return cd;
}

} // namespace neogecomp
