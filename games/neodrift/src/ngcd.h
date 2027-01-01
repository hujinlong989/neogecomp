// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Drift Out: New Technology: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program keeps the cartridge's table of command
// types, with a type of its own for a command that plays a track, and two bytes a command after it: how (looped or
// once) and the track. A looped track plays to its end and starts again, as on the CD. 8 songs the cartridge repeats
// are played once on the CD, long enough for a fight or a screen; here they repeat. Commands 22, 23, 2B, 2C, 2D, 2E,
// 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Neo Drift Out - New Technology (Japan)";
    cd.tracks = {
        {2, 8468964u, 0x467553f3u},
        {3, 8469552u, 0xc2d43c60u},
        {4, 8468964u, 0x94605059u},
        {5, 8114988u, 0x3e26b42fu},
        {6, 8837640u, 0x7c09cbf6u},
        {7, 8470140u, 0x2b36c44bu},
        {8, 8468964u, 0x47446e15u},
        {9, 8468964u, 0xf9c9d886u},
    };
    cd.songs = {
        {0x21, 2, false},
        {0x24, 3, false},
        {0x25, 4, false},
        {0x26, 5, false},
        {0x27, 6, false},
        {0x28, 7, false},
        {0x29, 8, false},
        {0x2A, 9, false},
    };
    cd.volume = 67;
    return cd;
}

} // namespace neogecomp
