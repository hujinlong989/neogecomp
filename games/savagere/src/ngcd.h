// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Savage Reign: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for
// a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD plays a
// looped track to its end and starts it again. 11 go back to an earlier part before the end, to the sample, and loop
// there (`loops`); the others start again, as on the CD. 2 songs the cartridge repeats are played once on the CD,
// long enough for a fight or a screen; here they repeat. Commands 40, 41, 42, 43, 44, 45, 46, 47, 4F, 51, 5F: no
// track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Fuuun Mokushiroku - Kakutou Sousei ~ Savage Reign (World) (En,Ja,Es,Pt) (Rev 1)";
    cd.tracks = {
        {2, 1662864u, 0x9316572bu},
        {3, 2391396u, 0x7f4198c6u},
        {4, 3086412u, 0xf872ddc9u},
        {5, 1030764u, 0x073c740cu},
        {6, 603876u, 0xc832453fu},
        {7, 842016u, 0xfddd2987u},
        {8, 4709292u, 0x64045236u},
        {9, 8981112u, 0x5d701087u},
        {10, 588588u, 0xad2df538u},
        {11, 8818824u, 0xca287cd1u},
        {12, 8587152u, 0x67ce0a68u},
        {14, 8978172u, 0xeed26f3du},
        {15, 8679468u, 0xe176d6adu},
        {17, 8858220u, 0xc1095ef0u},
        {18, 8725920u, 0x46eb5d30u},
        {20, 8511300u, 0xb1ea6d68u},
        {21, 8569512u, 0xe940cd6bu},
        {23, 8361360u, 0xdff61a7fu},
        {24, 1328880u, 0xc58f8f3bu},
        {25, 2273796u, 0x63c79454u},
        {27, 8273160u, 0xc8eaabb7u},
        {28, 3088764u, 0x82422142u},
        {29, 3156384u, 0xf1e6302au},
        {30, 4408824u, 0xdb945db2u},
        {31, 1177176u, 0xf1b46d89u},
        {32, 4667544u, 0xdee8b65eu},
        {33, 4346496u, 0x0467f5bcu},
        {34, 3226944u, 0xc1ee8fb0u},
        {35, 5269068u, 0xb32d4cbeu},
    };
    cd.songs = {
        {0x21, 9, false},
        {0x22, 11, false},
        {0x23, 12, false},
        {0x24, 14, false},
        {0x25, 15, false},
        {0x26, 17, false},
        {0x27, 18, false},
        {0x28, 20, false},
        {0x29, 21, false},
        {0x2A, 23, false},
        {0x2B, 27, false},
        {0x2C, 3, false},
        {0x2D, 8, false},
        {0x2E, 5, true},
        {0x2F, 25, true},
        {0x30, 2, true},
        {0x31, 24, true},
        {0x32, 6, true},
        {0x33, 28, false},
        {0x34, 7, true},
        {0x35, 4, false},
        {0x38, 29, false},
        {0x3A, 30, false},
        {0x3B, 35, false},
        {0x4A, 10, true},
        {0x4B, 31, false},
        {0x4C, 32, false},
        {0x4D, 33, false},
        {0x4E, 34, false},
        {0x50, 6, true},
    };
    cd.loops = {
        {9, 877758u, 5953500u, Join::Copy, 0},
        {11, 1412450u, 7408800u, Join::Copy, 0},
        {12, 738633u, 7408800u, Join::Copy, 0},
        {14, 3697412u, 6659100u, Join::Copy, 0},
        {15, 969449u, 4851000u, Join::Copy, 0},
        {17, 2123245u, 6041700u, Join::Copy, 0},
        {18, 1268906u, 6747300u, Join::Copy, 0},
        {20, 914292u, 5777100u, Join::Copy, 0},
        {21, 875850u, 6129900u, Join::Copy, 0},
        {23, 527004u, 4454100u, Join::Copy, 0},
        {27, 487459u, 4233600u, Join::Copy, 0},
    };
    cd.volume = 65;
    return cd;
}

} // namespace neogecomp
