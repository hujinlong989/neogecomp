// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Real Bout Fatal Fury Special: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program keeps the cartridge's table of command
// types, with a type of its own for a command that plays a track, and two bytes a command after it: how (looped or
// once) and the track. The CD plays a looped track to its end and starts it again. 11 go back to an earlier part
// before the end, to the sample, and loop there (`loops`); the others start again, as on the CD.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Real Bout Garou Densetsu Special ~ Real Bout Fatal Fury Special (World) (En,Ja,Es,Pt)";
    cd.tracks = {
        {2, 1307712u, 0xaa3ddeeeu},
        {3, 2861796u, 0x5a23b2beu},
        {4, 536256u, 0xeb1f01d5u},
        {5, 6964272u, 0x43a0c0c1u},
        {6, 6495636u, 0xf982f577u},
        {7, 7251804u, 0xc1b5a8c3u},
        {8, 6604416u, 0x27b5cac1u},
        {9, 7057176u, 0x8659a315u},
        {10, 6490344u, 0xcc435b83u},
        {11, 901992u, 0x8ef5a943u},
        {12, 1270668u, 0x4835dcccu},
        {13, 6617940u, 0xb11912e6u},
        {14, 7692804u, 0x9c0156b1u},
        {15, 6465648u, 0x55a2b77fu},
        {16, 6866664u, 0xae23d83au},
        {17, 6603240u, 0x0f7242dau},
        {18, 6505044u, 0x427f5bddu},
        {19, 901992u, 0x8ef5a943u},
        {20, 7024836u, 0x880a68a4u},
        {21, 6599124u, 0x38fbcf43u},
        {22, 6617352u, 0x0c8329d5u},
        {23, 6597360u, 0x9aa61812u},
        {24, 7056000u, 0x44d58c89u},
        {25, 4452924u, 0xd1712655u},
        {26, 940800u, 0x7fb91e81u},
        {27, 7541100u, 0x4b198b51u},
        {28, 1685796u, 0xd60da3bbu},
        {29, 3618552u, 0x6eacd1b8u},
        {30, 1178940u, 0x01b721e5u},
        {31, 660912u, 0x51c34c0du},
        {32, 17801700u, 0x777b5983u},
    };
    cd.songs = {
        {0x21, 7, false},
        {0x22, 8, false},
        {0x23, 6, false},
        {0x24, 15, false},
        {0x25, 13, false},
        {0x26, 21, false},
        {0x27, 22, false},
        {0x28, 17, false},
        {0x29, 18, false},
        {0x2A, 9, false},
        {0x2C, 10, false},
        {0x2D, 20, false},
        {0x2E, 16, false},
        {0x2F, 14, false},
        {0x30, 23, false},
        {0x31, 24, false},
        {0x32, 27, false},
        {0x33, 25, false},
        {0x34, 5, false},
        {0x35, 2, true},
        {0x36, 28, true},
        {0x37, 26, true},
        {0x38, 3, false},
        {0x3A, 11, true},
        {0x3B, 30, true},
        {0x3C, 31, true},
        {0x3D, 4, true},
        {0x3E, 19, true},
        {0x3F, 32, true},
        {0x40, 12, true},
        {0x42, 29, true},
    };
    cd.loops = {
        {5, 783056u, 4410000u, Join::Copy, 0},
        {6, 1448921u, 4674600u, Join::Copy, 0},
        {7, 914953u, 5424300u, Join::Copy, 0},
        {13, 3653373u, 5865300u, Join::Copy, 0},
        {15, 1055294u, 5203800u, Join::Copy, 0},
        {17, 668231u, 4101300u, Join::Copy, 0},
        {20, 1554322u, 4542300u, Join::Copy, 0},
        {22, 615550u, 5512500u, Join::Copy, 0},
        {23, 645848u, 5777100u, Join::Copy, 0},
        {24, 971144u, 4057200u, Join::Copy, 0},
        {27, 1689068u, 4806900u, Join::Copy, 0},
    };
    cd.volume = 83;
    return cd;
}

} // namespace neogecomp
