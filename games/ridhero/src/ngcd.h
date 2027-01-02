// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Riding Hero: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for a
// command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD plays a
// looped track to its end and starts it again. 9 go back to an earlier part before the end, to the sample, and loop
// there (`loops`); the others start again, as on the CD. Tracks 12, 17, 18, 22, 23, 26 are the cartridge's own music
// recorded, so they are left to the board. 2 songs the cartridge repeats are played once on the CD, long enough for a
// fight or a screen; here they repeat. Commands 29, 2A, 2D, 2F, 31, 36, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Riding Hero (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1021944u, 0x0722e830u},
        {3, 1260084u, 0xf77908e6u},
        {4, 2023896u, 0xe6c9d8beu},
        {5, 629160u, 0xab2f3590u},
        {6, 1638756u, 0xa920fd12u},
        {7, 1249500u, 0xc1e1f151u},
        {8, 1253616u, 0x8b384716u},
        {9, 1875720u, 0x7317dd2eu},
        {10, 1411788u, 0xb44f019eu},
        {11, 1522920u, 0x0a7aff51u},
        {13, 1715784u, 0xa28400c4u},
        {14, 1710492u, 0x5c4ea976u},
        {15, 2401980u, 0x717c55e1u},
        {16, 2035656u, 0x4634c53bu},
        {19, 2557800u, 0x227c19d5u},
        {20, 1338288u, 0x6b46f19fu},
        {21, 629748u, 0x1f09a21cu},
        {24, 35203560u, 0x902a2ce4u},
        {25, 9426816u, 0xf9d59aa8u},
        {27, 8973468u, 0x66843343u},
        {28, 6602652u, 0x7c8e304cu},
        {29, 2535456u, 0x911e1d0fu},
        {30, 2040360u, 0xbd2dec41u},
    };
    cd.songs = {
        {0x21, 6, false},
        {0x22, 7, false},
        {0x23, 27, false},
        {0x26, 9, false},
        {0x27, 8, false},
        {0x28, 3, false},
        {0x2B, 2, true},
        {0x2E, 21, true},
        {0x30, 25, false},
        {0x32, 10, false},
        {0x33, 11, false},
        {0x34, 24, false},
        {0x35, 28, false},
        {0x38, 29, false},
        {0x3B, 4, false},
        {0x3C, 5, true},
        {0x3F, 15, false},
        {0x40, 13, false},
        {0x42, 30, false},
        {0x44, 16, false},
        {0x45, 14, false},
        {0x46, 19, false},
        {0x48, 20, false},
    };
    cd.loops = {
        {4, 385323u, 1323000u, Join::Copy, 0},
        {9, 178744u, 882000u, Join::Copy, 0},
        {15, 120770u, 1411200u, Join::Copy, 0},
        {16, 150902u, 1323000u, Join::Copy, 0},
        {19, 136981u, 1543500u, Join::Copy, 0},
        {24, 5727616u, 34221600u, Join::Copy, 0},
        {25, 4875830u, 8423100u, Join::Copy, 0},
        {27, 1738060u, 7188300u, Join::Copy, 0},
        {30, 160378u, 1234800u, Join::Copy, 0},
    };
    cd.volume = 53;
    return cd;
}

} // namespace neogecomp
