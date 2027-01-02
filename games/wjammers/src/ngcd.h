// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Windjammers: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's 68000 program asks for tracks by number from many places, with no table by music command.
// Each command's song, recorded from the board, was matched with the disc's tracks by its notes, and with the
// program's own lists of tracks where it has them. A looped track plays to its end and starts again, as on the CD.
// Commands 05, 07, 0A, 0C: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Flying Power Disc ~ Windjammers (Japan) (En,Ja)";
    cd.tracks = {
        {2, 6405084u, 0xe40502b1u},
        {3, 6553848u, 0xca6d7cf4u},
        {4, 6585600u, 0x6a8a24c6u},
        {5, 4861584u, 0x3e18f1cbu},
        {6, 748524u, 0xfc3e124cu},
        {7, 843780u, 0xa24c37c0u},
        {8, 681492u, 0xd025d24au},
        {9, 7111272u, 0x03f44ba9u},
        {10, 5701836u, 0x4460649eu},
        {11, 6890772u, 0x168f3872u},
        {12, 5082084u, 0xadc0d256u},
        {13, 1576428u, 0x9e1aa415u},
        {14, 692076u, 0xe1d726e7u},
        {17, 452172u, 0xbd31c6cau},
        {18, 413364u, 0x6b8d7ffbu},
    };
    cd.songs = {
        {0x02, 5, false},
        {0x03, 6, true},
        {0x04, 14, true},
        {0x09, 17, true},
        {0x0B, 18, true},
        {0x0D, 8, true},
        {0x0E, 7, true},
        {0x0F, 4, false},
        {0x10, 3, false},
        {0x11, 9, false},
        {0x12, 11, false},
        {0x13, 10, false},
        {0x14, 2, false},
        {0x1B, 13, true},
        {0x1C, 12, false},
    };
    cd.volume = 81;
    return cd;
}

} // namespace neogecomp
