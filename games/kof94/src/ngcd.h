// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters '94: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "King of Fighters '94, The (World) (En,Ja) (Rev 1)";
    cd.tracks = {
        {2, 12569088u, 0xdd9be051u},
        {3, 12349176u, 0x759f187au},
        {4, 13043016u, 0x974bd094u},
        {5, 12877200u, 0x10779b2bu},
        {6, 12903660u, 0x5aac5c6fu},
        {7, 12349764u, 0x2fabf4bdu},
        {8, 12366816u, 0xafd9deeau},
        {9, 14170800u, 0xbc4664f0u},
        {10, 12162192u, 0xb6fde130u},
        {11, 13140624u, 0x209e3af6u},
        {12, 710892u, 0x02344d2eu},
        {13, 1074276u, 0xd9c5a77au},
        {14, 2288496u, 0xed538d2cu},
        {15, 1220100u, 0x2db74479u},
        {16, 5678904u, 0x0c6ce467u},
        {17, 6797868u, 0x559b949fu},
        {18, 2250276u, 0xf1fbbb3au},
        {19, 8379588u, 0xeb45180du},
        {20, 1918644u, 0xc01dde05u},
        {21, 2068584u, 0x8b0d5fafu},
        {22, 2295552u, 0xd1ebe709u},
        {23, 3440388u, 0x868aa659u},
    };
    cd.songs = {
        {0x21, 2, false},
        {0x22, 3, false},
        {0x23, 4, false},
        {0x24, 5, false},
        {0x25, 6, false},
        {0x26, 7, false},
        {0x27, 8, false},
        {0x28, 9, false},
        {0x29, 10, false},
        {0x2A, 20, true},
        {0x2B, 11, false},
        {0x2C, 17, false},
        {0x30, 12, true},
        {0x31, 13, true},
        {0x32, 14, false},
        {0x34, 18, true},
        {0x35, 19, true},
        {0x40, 15, true},
        {0x41, 16, true},
        {0x50, 21, true},
        {0x51, 22, true},
        {0x52, 22, true},
        {0x53, 23, true},
        {0x54, 23, true},
        {0x55, 23, true},
    };
    cd.loops = {
        {2, 687904u, 7801984u, Join::Cut, 0},
        {3, 1387040u, 6604832u, Join::Cut, 0},
        {4, 3957664u, 6949056u, Join::Cut, 0},
        {5, 1701248u, 6860512u, Join::Cut, 0},
        {6, 1706336u, 9645248u, Join::Cut, 0},
        {7, 640160u, 5123520u, Join::Copy, 8},
        {8, 1217056u, 6118432u, Join::Cut, 0},
        {9, 1952128u, 7701024u, Join::Cut, 0},
        {10, 0u, 6404960u, Join::Copy, 12},
        {11, 2509248u, 4828768u, Join::Cut, 0},
        {14, 143328u, 1664768u, Join::Match, 0},
        {17, 1916128u, 4657024u, Join::Cut, 0},
    };
    cd.volume = 100;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
