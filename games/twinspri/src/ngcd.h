// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Twinkle Star Sprites: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program has four bytes a music command, the track and how it is played
// (80, 84: looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. Track 10 is
// the cartridge's own music recorded, so it is left to the board. 2 songs the cartridge repeats are played once on
// the CD, long enough for a fight or a screen; here they repeat. Commands 08, 09, 0F, 28, 29, 2A, 2B, 2C, 3A: no
// track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Twinkle Star Sprites (Japan) (En,Ja)";
    cd.tracks = {
        {3, 665028u, 0x7f3558f1u},
        {4, 2269092u, 0x23da1bf9u},
        {5, 2429028u, 0x4bdea157u},
        {6, 663852u, 0x80afd8d5u},
        {7, 8523060u, 0x94aafc3fu},
        {8, 8360772u, 0xe2219817u},
        {9, 9799020u, 0xdcb73bf3u},
        {11, 11824680u, 0xa0df9749u},
        {12, 10254720u, 0xc42653adu},
        {13, 676200u, 0xe7f53c54u},
        {14, 9891924u, 0xbd03d009u},
        {15, 9855468u, 0x5afcffa3u},
        {16, 8419572u, 0x7a1da282u},
        {17, 8423100u, 0xee27fe3cu},
        {18, 9866640u, 0x4860db6du},
        {19, 2349648u, 0xfcf1c477u},
        {20, 2229108u, 0xd0690279u},
        {21, 7979160u, 0x7c20ca63u},
        {22, 9957192u, 0xe8233450u},
        {23, 746172u, 0x3fc22f18u},
        {24, 977256u, 0x82337857u},
        {25, 661500u, 0x95787488u},
        {26, 5795328u, 0x597c6317u},
    };
    cd.songs = {
        {0x04, 7, false},
        {0x05, 8, false},
        {0x06, 16, false},
        {0x07, 17, false},
        {0x0A, 24, true},
        {0x0B, 11, false},
        {0x0C, 18, false},
        {0x10, 9, false},
        {0x12, 14, false},
        {0x13, 15, false},
        {0x18, 25, true},
        {0x19, 3, true},
        {0x1A, 19, false},
        {0x1B, 6, true},
        {0x1C, 5, false},
        {0x1D, 23, true},
        {0x1E, 4, false},
        {0x1F, 20, false},
        {0x20, 22, false},
        {0x21, 12, false},
        {0x22, 13, true},
        {0x30, 21, false},
        {0x31, 26, false},
    };
    cd.volume = 62;
    return cd;
}

} // namespace neogecomp
