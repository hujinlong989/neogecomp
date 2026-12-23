// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Super Sidekicks 3: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Tokuten-ou 3 - Eikou e no Chousen ~ Super Sidekicks 3 - The Next Glory (World) (En,Ja,Fr,Es,It,Pt)";
    cd.tracks = {
        {2, 1220100u, 0xc89eb880u},
        {3, 5653032u, 0xaa932b48u},
        {4, 793800u, 0x08cd64a5u},
        {5, 2034480u, 0xf4d8dbd1u},
        {6, 1187172u, 0x3b380574u},
        {7, 29964480u, 0xa47a6f63u},
        {8, 29798664u, 0x9d0579fdu},
        {9, 29666364u, 0x185c0219u},
        {10, 1386504u, 0x9035b0a1u},
        {11, 1386504u, 0x7b054f9fu},
        {12, 1386504u, 0x8996ddc1u},
        {13, 1389444u, 0x953eeac5u},
        {14, 1386504u, 0xbb6933a4u},
        {15, 1386504u, 0x046941d1u},
        {16, 1386504u, 0x66574568u},
        {17, 6482700u, 0xc49cd0b6u},
        {19, 2217348u, 0x45942cb6u},
        {20, 730884u, 0xd5577c01u},
        {21, 1340640u, 0xde53606cu},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x22, 3, false},
        {0x23, 4, true},
        {0x24, 5, false},
        {0x25, 6, true},
        {0x26, 7, true},
        {0x27, 7, true},
        {0x28, 8, true},
        {0x29, 8, true},
        {0x2A, 9, true},
        {0x2B, 10, true},
        {0x2C, 11, true},
        {0x2D, 12, true},
        {0x2E, 13, true},
        {0x2F, 14, true},
        {0x30, 15, true},
        {0x31, 16, true},
        {0x32, 17, true},
        {0x37, 19, true},
        {0x48, 20, true},
        {0x49, 21, true},
    };
    cd.loops = {
        {3, 1091488u, 4674592u, Join::Match, 0},
        {5, 243872u, 1013856u, Join::Match, 0},
    };
    cd.volume = 94;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
