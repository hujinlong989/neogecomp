// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Last Blade 2: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its
// own for a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD
// plays a looped track to its end and starts it again. 3 go back to an earlier part before the end, to the sample,
// and loop there (`loops`); the others start again, as on the CD. Tracks 15, 16, 18 are the cartridge's own music
// recorded, so they are left to the board. One song the cartridge repeats is played once on the CD, long enough for a
// fight or a screen; here it repeats. Commands 2B, 2C: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Bakumatsu Roman Dainimaku - Gekka no Kenshi - Tsuki ni Saku Hana, Chiri Yuku Hana ~ The Last Blade 2 (Japan) (En,Ja,Es,Pt)";
    cd.tracks = {
        {2, 3263988u, 0xbebfe07bu},
        {3, 794388u, 0x11237f60u},
        {4, 1632288u, 0x7e3c903fu},
        {5, 3352188u, 0x422201efu},
        {6, 6174588u, 0x051b24abu},
        {7, 5733588u, 0x264aa25bu},
        {8, 5733588u, 0x148d3d74u},
        {9, 6174588u, 0xba340df8u},
        {10, 5733588u, 0x9568e0efu},
        {11, 5733588u, 0xbfe20a42u},
        {12, 5733588u, 0x700fefbeu},
        {13, 5733588u, 0x3c4d0f39u},
        {14, 6174588u, 0x8ef30db6u},
        {17, 5733588u, 0xac07e727u},
        {20, 6174588u, 0x903c0b50u},
        {21, 6174588u, 0x1cd3f8e5u},
        {22, 6174588u, 0x121fc06fu},
        {23, 4322388u, 0xa4c3f2c0u},
        {24, 970788u, 0x700813b2u},
        {25, 9041088u, 0x777a61cdu},
        {26, 9041088u, 0x1d879d91u},
        {27, 2470188u, 0x11609b9bu},
        {28, 2426088u, 0x8c0c309fu},
    };
    cd.songs = {
        {0x21, 7, false},
        {0x23, 10, false},
        {0x24, 8, false},
        {0x26, 13, false},
        {0x27, 11, false},
        {0x29, 17, false},
        {0x2A, 12, false},
        {0x2D, 5, false},
        {0x30, 27, true},
        {0x31, 28, true},
        {0x32, 2, false},
        {0x33, 3, true},
        {0x34, 6, false},
        {0x35, 9, false},
        {0x36, 14, false},
        {0x37, 20, false},
        {0x38, 4, true},
        {0x39, 21, false},
        {0x3A, 22, false},
        {0x3B, 23, false},
        {0x3C, 25, false},
        {0x3D, 26, false},
        {0x3E, 24, true},
    };
    cd.loops = {
        {12, 1425551u, 4806900u, Join::Copy, 0},
        {25, 2227523u, 6085800u, Join::Copy, 0},
        {26, 500623u, 5071500u, Join::Copy, 0},
    };
    cd.volume = 101;
    return cd;
}

} // namespace neogecomp
