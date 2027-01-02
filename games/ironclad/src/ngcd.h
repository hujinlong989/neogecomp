// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ironclad: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for a
// command that plays a track, and two bytes a command after it: how (looped or once) and the track. A looped track
// plays to its end and starts again, as on the CD. One song the cartridge repeats is played once on the CD, long
// enough for a fight or a screen; here it repeats. Commands 5D, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Choutetsu Brikin'ger ~ Ironclad - Tesshou Rusha (Japan) (En,Ja)";
    cd.tracks = {
        {3, 1330056u, 0x7ae89759u},
        {4, 3766728u, 0x9034eed7u},
        {5, 12496176u, 0x8a41b840u},
        {6, 11942280u, 0xeadfdbb7u},
        {7, 13973232u, 0xae837737u},
        {8, 14655900u, 0x51d9f0feu},
        {9, 18477900u, 0xbcaaa60fu},
        {10, 14705292u, 0x4b25ed71u},
        {11, 4833948u, 0x1d227b8eu},
        {12, 2249100u, 0x47ce0bbfu},
        {13, 18985344u, 0x06271736u},
        {14, 10011288u, 0xdd30d558u},
        {15, 9816072u, 0x99b8b8e6u},
        {16, 13186488u, 0x46a31eafu},
        {17, 750288u, 0x59bb8f22u},
        {18, 1631700u, 0xbe655f4du},
        {19, 6914880u, 0x81a30512u},
        {20, 1852788u, 0x74c4eddeu},
    };
    cd.songs = {
        {0x22, 20, true},
        {0x23, 7, false},
        {0x24, 15, false},
        {0x25, 6, false},
        {0x26, 5, false},
        {0x27, 14, false},
        {0x28, 10, false},
        {0x29, 4, false},
        {0x2A, 11, false},
        {0x2B, 16, false},
        {0x2C, 12, true},
        {0x2D, 8, false},
        {0x2E, 13, false},
        {0x2F, 9, false},
        {0x32, 3, true},
        {0x36, 19, false},
        {0x38, 17, true},
        {0x3A, 18, false},
        {0x40, 7, false},
        {0x41, 15, false},
        {0x42, 15, false},
        {0x43, 11, false},
        {0x44, 10, false},
        {0x45, 16, false},
        {0x46, 7, false},
    };
    cd.volume = 89;
    return cd;
}

} // namespace neogecomp
