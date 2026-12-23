// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Samurai Shodown II: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Shin Samurai Spirits - Haoumaru Jigokuhen ~ Samurai Shodown II (World) (En,Ja)";
    cd.tracks = {
        {2, 3021732u, 0x31c16091u},
        {3, 4805724u, 0x7c7bba25u},
        {4, 10598700u, 0x894fbe1du},
        {5, 8160264u, 0xa54cbe06u},
        {6, 9080484u, 0x826b1013u},
        {7, 9867816u, 0xb541f13cu},
        {8, 4388832u, 0xb9ae3117u},
        {9, 6973680u, 0x08ff2719u},
        {10, 8661240u, 0xa8cbcfb2u},
        {11, 8965824u, 0xb018f079u},
        {12, 3235176u, 0xd74e6910u},
        {13, 9199848u, 0xfbdb55a9u},
        {14, 7770420u, 0x7ac40904u},
        {15, 7874496u, 0xb61a6be1u},
        {16, 9200436u, 0x091d9fdfu},
        {17, 7794528u, 0x70f01e4eu},
        {18, 5474868u, 0xf248107du},
        {19, 7647528u, 0x1cae41cfu},
        {20, 7668108u, 0xe0c4a093u},
        {21, 1126020u, 0x7ad860abu},
        {22, 1835148u, 0x6bd18a2fu},
        {23, 749700u, 0xa36af4d7u},
        {24, 616812u, 0xd0e10072u},
        {25, 1103088u, 0xc98dfb61u},
        {26, 837900u, 0x48efd514u},
        {27, 1589364u, 0x3da1eaabu},
        {28, 1014300u, 0x3611f066u},
        {29, 2031540u, 0xd1d66967u},
        {30, 2162664u, 0x3d22d3fau},
        {31, 2370816u, 0xedbfcc91u},
        {32, 1098972u, 0x810f50efu},
        {33, 3298092u, 0x21b317aau},
        {34, 1587012u, 0x7d8af7f8u},
        {35, 2962932u, 0x2c7fd76cu},
        {36, 2156196u, 0xee796015u},
        {37, 968436u, 0xeafffd6bu},
        {38, 573300u, 0xd9b37da3u},
    };
    cd.songs = {
        {0x21, 3, false},
        {0x22, 8, false},
        {0x23, 11, false},
        {0x24, 18, false},
        {0x25, 4, false},
        {0x26, 6, false},
        {0x27, 19, false},
        {0x28, 14, false},
        {0x29, 12, false},
        {0x2A, 17, false},
        {0x2B, 7, false},
        {0x2C, 10, false},
        {0x2D, 2, true},
        {0x2E, 23, true},
        {0x2F, 25, true},
        {0x30, 9, false},
        {0x31, 5, false},
        {0x32, 13, false},
        {0x33, 16, false},
        {0x34, 15, false},
        {0x35, 26, true},
        {0x36, 27, true},
        {0x37, 28, true},
        {0x38, 22, false},
        {0x39, 29, false},
        {0x3A, 30, false},
        {0x3B, 31, false},
        {0x3C, 21, true},
        {0x3D, 36, false},
        {0x40, 35, false},
        {0x41, 33, true},
        {0x42, 37, true},
        {0x43, 32, true},
        {0x44, 20, false},
        {0x45, 34, true},
        {0x46, 38, true},
        {0x47, 24, true},
    };
    cd.loops = {
        {3, 1708896u, 4079232u, Join::Match, 0},
        {4, 1254848u, 6200000u, Join::Cut, 0},
        {5, 749728u, 4239808u, Join::Copy, 14},
        {6, 352800u, 5973280u, Join::Copy, 0},
        {7, 569888u, 2817376u, Join::Copy, -11},
        {8, 286656u, 3583104u, Join::Match, 0},
        {9, 1155424u, 4101568u, Join::Copy, -8},
        {10, 1609664u, 4401856u, Join::Copy, 0},
        {11, 283136u, 4494272u, Join::Copy, -12},
        {12, 396928u, 2271136u, Join::Match, 0},
        {13, 174592u, 4553824u, Join::Cut, 0},
        {14, 3307520u, 6548832u, Join::Match, 0},
        {15, 1211616u, 4390976u, Join::Cut, 0},
        {16, 914560u, 5142144u, Join::Cut, 0},
        {17, 2072704u, 6780352u, Join::Match, 0},
        {18, 1334048u, 4652544u, Join::Match, 0},
        {19, 563296u, 3951072u, Join::Copy, 10},
        {20, 4828960u, 6868544u, Join::Match, 0},
        {22, 220512u, 1003264u, Join::Match, 0},
        {29, 551264u, 1080448u, Join::Match, 0},
        {30, 275648u, 1422208u, Join::Match, 0},
        {31, 275648u, 1477344u, Join::Match, 0},
        {35, 0u, 1260768u, Join::Copy, 5},
        {36, 330752u, 1289920u, Join::Match, 0},
    };
    cd.volume = 61;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
