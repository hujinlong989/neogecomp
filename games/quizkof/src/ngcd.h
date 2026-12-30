// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Quiz King of Fighters: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its
// own for a command that plays a track, and two bytes a command after it: how (looped or once) and the track. A
// looped track plays to its end and starts again, as on the CD. 9 songs the cartridge repeats are played once on the
// CD, long enough for a fight or a screen; here they repeat. Commands 52, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Quiz King of Fighters (Japan)";
    cd.tracks = {
        {2, 4779264u, 0x9fd40e78u},
        {3, 7095984u, 0x1bbbd3dcu},
        {4, 952560u, 0xc1518669u},
        {5, 1358280u, 0x974110e3u},
        {6, 1412964u, 0xb68293e1u},
        {7, 5600700u, 0x3121011au},
        {8, 5633040u, 0x1d371edfu},
        {9, 5742996u, 0x98769ddeu},
        {10, 5924688u, 0x50c3494du},
        {11, 5918808u, 0x58b5bcacu},
        {12, 1127784u, 0xdab13b74u},
        {13, 5812968u, 0xd2e5ecdfu},
        {14, 7407036u, 0x998aef9eu},
        {15, 5902344u, 0xaf5a2d88u},
        {16, 5812968u, 0x32fdcb28u},
        {17, 5761224u, 0x533bc81fu},
        {18, 5918220u, 0xc642ea82u},
        {19, 5706540u, 0x8ed2a20cu},
        {20, 6087564u, 0x6ef49078u},
        {21, 2222640u, 0xcf0af740u},
        {22, 662088u, 0x94d16aaau},
        {23, 2182068u, 0x6dc320e1u},
        {24, 2232048u, 0x754bbc5cu},
        {25, 2175012u, 0x3b831d14u},
        {26, 5874120u, 0x0047c8b4u},
        {27, 5880588u, 0x32d57427u},
        {28, 6061692u, 0x95656894u},
        {29, 717360u, 0xffa16beeu},
        {30, 1890420u, 0xe5b43c30u},
        {31, 5883528u, 0x96a7b60au},
        {32, 1929816u, 0xf28282b7u},
        {33, 849072u, 0x89284407u},
        {34, 618576u, 0xc9cb0acfu},
        {35, 1191876u, 0x3ed40999u},
        {36, 663264u, 0xa7b50374u},
        {37, 6766116u, 0x71f789bcu},
        {38, 5819436u, 0xb7b70313u},
        {39, 5919396u, 0x98992f0du},
        {40, 4551708u, 0x08d5de69u},
        {41, 6437424u, 0xfd4e9168u},
        {42, 740292u, 0xc34a30c5u},
        {43, 2022720u, 0x63e38a0fu},
        {44, 2294964u, 0xea6888fau},
        {45, 1191288u, 0x2177ff2bu},
        {46, 2407860u, 0xbb858c22u},
        {47, 3299856u, 0x4ab96b2eu},
        {48, 5575416u, 0x8a999e88u},
        {49, 2590728u, 0xbe818cc9u},
    };
    cd.songs = {
        {0x22, 2, false},
        {0x23, 5, true},
        {0x24, 4, true},
        {0x25, 3, false},
        {0x29, 32, true},
        {0x2A, 36, true},
        {0x2B, 37, false},
        {0x2C, 49, false},
        {0x2D, 23, true},
        {0x2E, 24, false},
        {0x2F, 25, true},
        {0x30, 22, true},
        {0x31, 29, true},
        {0x32, 30, true},
        {0x33, 6, true},
        {0x35, 35, true},
        {0x37, 33, true},
        {0x38, 44, false},
        {0x39, 45, true},
        {0x3A, 20, false},
        {0x3B, 16, false},
        {0x3C, 34, true},
        {0x40, 26, false},
        {0x41, 31, false},
        {0x42, 7, false},
        {0x44, 18, false},
        {0x45, 10, false},
        {0x46, 9, false},
        {0x47, 11, false},
        {0x48, 12, true},
        {0x49, 13, false},
        {0x4A, 14, false},
        {0x4B, 15, false},
        {0x4C, 17, false},
        {0x4E, 19, false},
        {0x4F, 38, false},
        {0x50, 48, false},
        {0x51, 21, false},
        {0x54, 40, false},
        {0x55, 39, false},
        {0x56, 41, false},
        {0x57, 8, false},
        {0x58, 27, false},
        {0x59, 28, false},
        {0x5A, 47, false},
        {0x5B, 46, false},
        {0x5C, 42, true},
        {0x5D, 43, true},
    };
    cd.volume = 77;
    return cd;
}

} // namespace neogecomp
