// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Top Player's Golf: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its
// own for a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD
// plays a looped track to its end and starts it again. 4 go back to an earlier part before the end, to the sample,
// and loop there (`loops`); the others start again, as on the CD. Commands 27, 28, 2D, 2E, 2F, 30, 31, 32, 3A: no
// track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Top Player's Golf (Japan) (En,Ja)";
    cd.tracks = {
        {2, 640332u, 0x1617d234u},
        {3, 606228u, 0x1a226409u},
        {4, 632688u, 0x1269cadbu},
        {5, 623868u, 0x0680096cu},
        {6, 7522872u, 0xba61063eu},
        {7, 25058208u, 0x59d6a465u},
        {8, 21159768u, 0x3132cad3u},
        {9, 22515696u, 0x68bb8d79u},
        {10, 23273628u, 0x25c8c406u},
        {11, 637392u, 0x8b0bf619u},
        {12, 645624u, 0xe0681799u},
        {13, 1594656u, 0x00b1778eu},
        {14, 1327704u, 0x28a56475u},
        {15, 1337112u, 0xe0ca55a2u},
        {16, 625044u, 0xa4f33fb0u},
        {17, 2357292u, 0x4dd0690cu},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x22, 3, true},
        {0x23, 4, true},
        {0x24, 5, true},
        {0x25, 6, false},
        {0x26, 7, false},
        {0x29, 8, false},
        {0x2B, 9, false},
        {0x2C, 10, false},
        {0x33, 11, true},
        {0x34, 12, true},
        {0x35, 13, true},
        {0x37, 14, true},
        {0x38, 15, true},
        {0x39, 16, true},
        {0x3B, 17, false},
    };
    cd.loops = {
        {7, 486844u, 16890300u, Join::Copy, 0},
        {8, 490512u, 14288400u, Join::Copy, 0},
        {9, 511436u, 17066700u, Join::Copy, 0},
        {10, 523456u, 17640000u, Join::Copy, 0},
    };
    cd.volume = 79;
    return cd;
}

} // namespace neogecomp
