// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Metal Slug 2: Super Vehicle-001/II: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's 68000 program asks for a track where the cartridge's
// sends a music command, and its tables stand in the same order: put side by side, they give each command's track.
// The CD plays a looped track to its end and starts it again. 11 go back to an earlier part before the end, to the
// sample, and loop there (`loops`); the others start again, as on the CD.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Metal Slug 2 (World) (En,Ja)";
    cd.tracks = {
        {2, 13603380u, 0xa063e80du},
        {3, 5675376u, 0xfa36f6cbu},
        {4, 4100124u, 0x2fd7f92du},
        {5, 14444220u, 0xddc85bdcu},
        {6, 12370344u, 0xd8be01bdu},
        {7, 12689628u, 0x0e7dafa1u},
        {8, 13610436u, 0x022c2d53u},
        {9, 15833664u, 0xd7aed2ffu},
        {10, 13092996u, 0xa095a513u},
        {11, 13229412u, 0x17fe46b9u},
        {12, 11593008u, 0xd353c08du},
        {13, 12998328u, 0x0aa6a674u},
        {14, 8644188u, 0x87a730e8u},
        {15, 9640848u, 0x7c852accu},
        {16, 780276u, 0x3de0e0deu},
        {17, 836136u, 0x2ebfbdd3u},
        {18, 1492344u, 0xd5fa41a4u},
        {19, 4220076u, 0xfaabebf3u},
    };
    cd.songs = {
        {0x20, 17, true},
        {0x21, 5, false},
        {0x22, 6, false},
        {0x23, 7, false},
        {0x24, 8, false},
        {0x25, 9, false},
        {0x26, 10, false},
        {0x27, 11, false},
        {0x28, 12, false},
        {0x29, 13, false},
        {0x2A, 2, false},
        {0x2B, 14, false},
        {0x2C, 15, false},
        {0x2D, 16, true},
        {0x2E, 3, false},
        {0x2F, 18, true},
        {0x30, 4, false},
        {0x31, 19, true},
    };
    cd.loops = {
        {2, 3183240u, 11069100u, Join::Copy, 0},
        {4, 1195260u, 3087000u, Join::Copy, 0},
        {5, 4248410u, 11113200u, Join::Copy, 0},
        {7, 4781376u, 8775900u, Join::Copy, 0},
        {8, 4987624u, 9349200u, Join::Copy, 0},
        {9, 4385370u, 12039300u, Join::Copy, 0},
        {10, 2754116u, 11157300u, Join::Copy, 0},
        {11, 3804906u, 10187100u, Join::Copy, 0},
        {13, 4676337u, 8555400u, Join::Copy, 0},
        {14, 1432830u, 7938000u, Join::Copy, 0},
        {15, 3482398u, 7629300u, Join::Copy, 0},
    };
    cd.volume = 44;
    return cd;
}

} // namespace neogecomp
