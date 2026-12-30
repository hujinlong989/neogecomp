// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Soccer Brawl: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for
// a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD plays a
// looped track to its end and starts it again. 6 go back to an earlier part before the end, to the sample, and loop
// there (`loops`); the others start again, as on the CD. Tracks 8, 9, 10, 11, 12 are the cartridge's own music
// recorded, so they are left to the board. One song the cartridge repeats is played once on the CD, long enough for a
// fight or a screen; here it repeats. Commands 35, 37, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Soccer Brawl (World)";
    cd.tracks = {
        {2, 670908u, 0x4c1b007cu},
        {3, 1909824u, 0xa0431b3cu},
        {4, 2648352u, 0x4a922924u},
        {5, 2262624u, 0x149142d1u},
        {6, 2666580u, 0x399c9eebu},
        {7, 844368u, 0x7128e879u},
        {13, 2518992u, 0xbecef11au},
        {14, 2093280u, 0x58855dedu},
        {15, 582120u, 0x16747063u},
        {16, 1920996u, 0x11103e25u},
        {17, 2283792u, 0x5871ebc2u},
    };
    cd.songs = {
        {0x25, 3, false},
        {0x2C, 4, false},
        {0x2D, 5, false},
        {0x2E, 6, false},
        {0x2F, 13, false},
        {0x30, 16, true},
        {0x31, 15, true},
        {0x32, 14, false},
        {0x33, 17, false},
        {0x34, 7, true},
        {0x36, 2, true},
    };
    cd.loops = {
        {3, 296260u, 970200u, Join::Copy, 0},
        {4, 425595u, 1675800u, Join::Copy, 0},
        {5, 725495u, 1543500u, Join::Copy, 0},
        {6, 524202u, 1587600u, Join::Copy, 0},
        {13, 370704u, 1323000u, Join::Copy, 0},
        {14, 253202u, 1234800u, Join::Copy, 0},
    };
    cd.volume = 41;
    return cd;
}

} // namespace neogecomp
