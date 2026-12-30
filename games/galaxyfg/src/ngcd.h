// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Galaxy Fight: Universal Warriors: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's 68000 program asks for tracks by number from many
// places, with no table by music command. Each command's song, recorded from the board, was matched with the disc's
// tracks by its notes, and with the program's own lists of tracks where it has them. A looped track plays to its end
// and starts again, as on the CD. Commands 20, 23, 24, 26, 28, 2A, 2D, 30, 33, 35, 37, 3A, 3C, 3E, 41, 42, 49, 4A,
// 4C, 4D, 50, 51, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Galaxy Fight - Universal Warriors (Japan) (En,Ja,Es)";
    cd.tracks = {
        {4, 12260976u, 0xd67e90afu},
        {5, 12260976u, 0x1c38a368u},
        {6, 12260976u, 0xcb2ce536u},
        {7, 12260976u, 0x90c163d5u},
        {8, 12260976u, 0x90aa9daeu},
        {9, 12260976u, 0x26ee4f37u},
        {10, 12260976u, 0xc6329a94u},
        {11, 12260976u, 0xf96e2cb5u},
        {12, 12260976u, 0x76b14347u},
        {13, 12260976u, 0x42a9ab83u},
        {14, 12657876u, 0xef83a2e3u},
        {15, 12260976u, 0xd694b9b0u},
        {19, 2780064u, 0x9a373f08u},
        {20, 2779476u, 0xb089b50fu},
        {21, 2780064u, 0xb1afae77u},
    };
    cd.songs = {
        {0x22, 12, false},
        {0x27, 9, false},
        {0x29, 10, false},
        {0x2B, 7, false},
        {0x2E, 6, false},
        {0x31, 13, false},
        {0x34, 11, false},
        {0x36, 8, false},
        {0x38, 4, false},
        {0x3B, 14, false},
        {0x3D, 5, false},
        {0x3F, 15, false},
        {0x43, 19, false},
        {0x45, 21, false},
        {0x47, 20, false},
    };
    cd.volume = 68;
    return cd;
}

} // namespace neogecomp
