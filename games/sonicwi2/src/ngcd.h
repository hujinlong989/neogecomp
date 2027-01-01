// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aero Fighters 2: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's 68000 program asks for a track where the cartridge's sends a music command, and its
// tables stand in the same order: put side by side, they give each command's track. The CD plays a looped track to
// its end and starts it again. One goes back to an earlier part before the end, to the sample, and loops there
// (`loops`); the others start again, as on the CD. Commands 20, 31, 32, 3F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Sonic Wings 2 ~ Aero Fighters 2 (World) (En,Ja)";
    cd.tracks = {
        {3, 1885128u, 0x932728cbu},
        {4, 2235576u, 0x153439ddu},
        {5, 7686924u, 0xd0818b40u},
        {6, 8013264u, 0xdce14feeu},
        {7, 4220664u, 0x47899175u},
        {8, 7371168u, 0xd54dfca9u},
        {9, 6761412u, 0x76a10ec7u},
        {10, 4728696u, 0x9782a2e3u},
        {11, 7467600u, 0x0c57209au},
        {12, 7587552u, 0xd2e40d8eu},
        {13, 8805888u, 0xf67e0296u},
        {14, 7928004u, 0x21b83956u},
        {15, 6947808u, 0xef0d55abu},
        {16, 3112872u, 0xeeca6452u},
        {17, 9439164u, 0xb5a42738u},
        {18, 10183572u, 0xd925e784u},
        {21, 1444128u, 0xc7d45284u},
        {22, 1536444u, 0xe4f165ebu},
        {23, 1535268u, 0x2da0ee06u},
        {24, 1431780u, 0xee126f2au},
        {25, 1504692u, 0xbcb1314cu},
        {26, 1338288u, 0xad8e3624u},
        {27, 1333584u, 0x5bc4294eu},
        {28, 1442952u, 0xb6db6386u},
        {29, 1461768u, 0x3d8f1c8cu},
        {30, 1471764u, 0x9f2487a6u},
        {31, 1418256u, 0x9f6dc726u},
        {32, 3271044u, 0x9310b8ebu},
    };
    cd.songs = {
        {0x21, 3, true},
        {0x22, 4, false},
        {0x23, 5, false},
        {0x24, 6, false},
        {0x25, 7, false},
        {0x26, 8, false},
        {0x27, 9, false},
        {0x28, 10, false},
        {0x29, 11, false},
        {0x2A, 12, false},
        {0x2B, 13, false},
        {0x2C, 14, false},
        {0x2D, 15, false},
        {0x2E, 16, false},
        {0x2F, 17, false},
        {0x30, 18, false},
        {0x33, 21, true},
        {0x34, 32, true},
        {0x35, 22, true},
        {0x36, 23, true},
        {0x37, 24, true},
        {0x38, 25, true},
        {0x39, 26, true},
        {0x3A, 27, true},
        {0x3B, 28, true},
        {0x3C, 29, true},
        {0x3D, 30, true},
        {0x3E, 31, true},
    };
    cd.loops = {
        {16, 1620830u, 2513700u, Join::Copy, 0},
    };
    cd.volume = 60;
    return cd;
}

} // namespace neogecomp
