// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Super Sidekicks: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the
// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Super Sidekicks - Tokuten-ou (Japan) (En,Ja)";
    cd.tracks = {
        {2, 972552u, 0xee74a54fu},
        {3, 3409812u, 0x11b7cd00u},
        {4, 9877224u, 0xb31571eeu},
        {5, 1146012u, 0x8cc5b4b9u},
        {6, 1164828u, 0x6f39c159u},
        {7, 1751064u, 0xd567c5bcu},
        {8, 612108u, 0xf09fa97bu},
        {9, 863184u, 0x0a70bf79u},
        {10, 731472u, 0x4aa82049u},
        {11, 10051860u, 0xeb594176u},
        {12, 1146012u, 0x00fa4fdbu},
        {13, 9437988u, 0x45657a27u},
        {14, 14014392u, 0xbd38ac8au},
        {15, 1826916u, 0x94ccc311u},
    };
    cd.songs = {
        {0x21, 3, false},
        {0x22, 9, true},
        {0x23, 4, false},
        {0x24, 6, true},
        {0x25, 11, false},
        {0x26, 7, false},
        {0x27, 2, true},
        {0x28, 13, false},
        {0x29, 8, true},
        {0x2B, 5, true},
        {0x2C, 12, true},
        {0x2D, 10, true},
        {0x2F, 14, true},
        {0x30, 15, true},
    };
    cd.loops = {
        {3, 1367104u, 2701120u, Join::Match, 0},
        {4, 1234816u, 6800832u, Join::Copy, 9},
        {7, 54432u, 998848u, Join::Blend, 0},
        {11, 220512u, 1849408u, Join::Copy, -15},
        {13, 749728u, 5751104u, Join::Copy, -13},
    };
    cd.volume = 100;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
