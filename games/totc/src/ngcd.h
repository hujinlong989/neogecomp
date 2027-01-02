// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Treasure of the Caribbean: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's 68000 program asks for tracks by number from many
// places, with no table by music command. Each command's song, recorded from the board, was matched with the disc's
// tracks by its notes, and with the program's own lists of tracks where it has them. The CD plays a looped track to
// its end and starts it again. 8 go back to an earlier part before the end, to the sample, and loop there (`loops`);
// the others start again, as on the CD. Tracks 2, 11, 12, 13 are the cartridge's own music recorded, so they are left
// to the board. Commands 86, 8A, 8F, 95, 96, 97, 99: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Treasure of the Caribbean (France) (En,Ja) (Unl)";
    cd.tracks = {
        {3, 18345012u, 0x2d2f93cdu},
        {4, 19757388u, 0xc0f7bcd5u},
        {5, 17993388u, 0x9de609f7u},
        {6, 23087820u, 0xa45303aeu},
        {7, 17993388u, 0x9de609f7u},
        {8, 19187028u, 0xae4b5c9eu},
        {9, 20109012u, 0xa710ec73u},
        {10, 17122560u, 0xae672ab8u},
        {14, 2289672u, 0xa9d82a63u},
    };
    cd.songs = {
        {0x80, 4, false},
        {0x81, 6, false},
        {0x85, 3, false},
        {0x88, 5, false},
        {0x89, 7, false},
        {0x8C, 10, false},
        {0x8D, 8, false},
        {0x8E, 9, false},
        {0x98, 14, false},
    };
    cd.loops = {
        {3, 661223u, 17595900u, Join::Copy, 0},
        {5, 617275u, 13318200u, Join::Copy, 0},
        {6, 568215u, 14420700u, Join::Copy, 0},
        {7, 617275u, 13318200u, Join::Copy, 0},
        {8, 1327185u, 18610200u, Join::Copy, 0},
        {9, 5733520u, 20021400u, Join::Copy, 0},
        {10, 733650u, 16317000u, Join::Copy, 0},
        {14, 619953u, 2205000u, Join::Copy, 0},
    };
    cd.volume = 30;
    return cd;
}

} // namespace neogecomp
