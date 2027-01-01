// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Last Resort: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for a
// command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD plays a
// looped track to its end and starts it again. 5 go back to an earlier part before the end, to the sample, and loop
// there (`loops`); the others start again, as on the CD. One song the cartridge repeats is played once on the CD,
// long enough for a fight or a screen; here it repeats. Commands 4B, 50, 51, 52, 53, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Last Resort (Japan) (En,Ja)";
    cd.tracks = {
        {2, 6274548u, 0x86d3cd90u},
        {3, 5251428u, 0xe8f93573u},
        {4, 10090668u, 0xcbdd5b45u},
        {5, 8177316u, 0xff46e5feu},
        {6, 9577344u, 0x7aac88a3u},
        {7, 656796u, 0x6d190692u},
        {8, 1114260u, 0xb2c26296u},
        {9, 1201872u, 0xb9d93154u},
        {10, 746172u, 0xefc005d8u},
        {11, 6482700u, 0x261d0a4bu},
        {12, 8214360u, 0x0350ab4bu},
        {13, 8671824u, 0x9a2d8abfu},
        {14, 1494696u, 0xfe738c91u},
        {15, 7683396u, 0x527ee7b3u},
        {16, 6980736u, 0x8117dc4cu},
        {17, 2179128u, 0xa5b422abu},
        {18, 9836652u, 0x65a5f7aeu},
        {19, 2844744u, 0xfd07b088u},
    };
    cd.songs = {
        {0x25, 16, false},
        {0x2B, 12, false},
        {0x2C, 13, false},
        {0x32, 18, false},
        {0x33, 4, false},
        {0x34, 6, false},
        {0x35, 15, false},
        {0x36, 8, true},
        {0x37, 9, true},
        {0x39, 10, true},
        {0x40, 3, false},
        {0x41, 11, false},
        {0x42, 5, false},
        {0x43, 17, false},
        {0x44, 2, false},
        {0x45, 7, true},
        {0x46, 14, true},
        {0x55, 19, false},
    };
    cd.loops = {
        {4, 1270986u, 7408800u, Join::Copy, 0},
        {6, 602335u, 7011900u, Join::Copy, 0},
        {12, 1494599u, 6791400u, Join::Copy, 0},
        {18, 592740u, 6218100u, Join::Copy, 0},
        {19, 147927u, 2072700u, Join::Copy, 0},
    };
    cd.volume = 73;
    return cd;
}

} // namespace neogecomp
