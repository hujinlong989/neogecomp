// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Super Sidekicks 2: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Tokuten-ou 2 ~ Super Sidekicks 2 - The World Championship (Japan) (En,Ja,Es)";
    cd.tracks = {
        {2, 902580u, 0x7ba8daa0u},
        {3, 2281440u, 0x3e91218eu},
        {4, 819084u, 0xa15c5fe0u},
        {5, 875532u, 0x5c66122fu},
        {6, 5337864u, 0x5e5e82ffu},
        {7, 28175196u, 0x6fddbd75u},
        {8, 28354536u, 0xd9594059u},
        {9, 29527596u, 0x334fdb3du},
        {10, 27479004u, 0x5a04d5aeu},
        {11, 897876u, 0xb8cba929u},
        {12, 8874096u, 0x925c9d41u},
        {13, 1100148u, 0x58c37b1cu},
        {14, 1110144u, 0xef415579u},
        {15, 1380036u, 0xc66f68e5u},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x22, 3, false},
        {0x23, 4, true},
        {0x24, 5, true},
        {0x25, 6, false},
        {0x26, 7, false},
        {0x27, 8, false},
        {0x28, 9, false},
        {0x29, 10, false},
        {0x2B, 11, true},
        {0x2C, 12, false},
        {0x2D, 13, false},
        {0x2E, 14, false},
        {0x2F, 15, true},
    };
    cd.loops = {
        {3, 176384u, 1102496u, Join::Match, 0},
        {6, 694592u, 4520224u, Join::Match, 0},
        {7, 0u, 22415552u, Join::Copy, 10},
        {8, 391968u, 8173792u, Join::Cut, 0},
        {9, 7993536u, 22166912u, Join::Cut, 0},
        {10, 493376u, 20833088u, Join::Cut, 0},
        {12, 341792u, 7904896u, Join::Match, 0},
        {13, 16832u, 363808u, Join::Match, 0},
        {14, 65824u, 399104u, Join::Match, 0},
    };
    cd.volume = 63;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
