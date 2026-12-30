// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Street Hoop: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's 68000 program has a table with the track of each music command and how it is played (looped
// or once). A looped track plays to its end and starts again, as on the CD. 2 songs the cartridge repeats are played
// once on the CD, long enough for a fight or a screen; here they repeat.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Dunk Dream ~ Street Slam ~ Street Hoop (World)";
    cd.tracks = {
        {2, 14057904u, 0x5e7a4c2eu},
        {3, 14140224u, 0x181fcfa8u},
        {4, 13923840u, 0x9eb13197u},
        {5, 14283696u, 0xef579a3bu},
        {6, 13937364u, 0x99190dc6u},
        {7, 3229884u, 0xe3419be7u},
        {8, 1144836u, 0x0251aaa8u},
        {9, 784980u, 0x1b8071aeu},
        {10, 9086364u, 0xab006c2fu},
        {11, 691488u, 0x354a9e29u},
        {12, 6250440u, 0xd4cb27b8u},
    };
    cd.songs = {
        {0x01, 2, false},
        {0x02, 3, false},
        {0x03, 4, false},
        {0x04, 5, false},
        {0x05, 6, false},
        {0x06, 7, false},
        {0x07, 8, true},
        {0x08, 9, true},
        {0x09, 10, false},
        {0x0A, 11, true},
        {0x0B, 12, false},
    };
    cd.volume = 146;
    return cd;
}

} // namespace neogecomp
