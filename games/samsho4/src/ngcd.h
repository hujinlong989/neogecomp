// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Samurai Shodown IV: Amakusa's Revenge: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program keeps the cartridge's table of command
// types, with a type of its own for a command that plays a track, and two bytes a command after it: how (looped or
// once) and the track. A looped track plays to its end and starts again, as on the CD.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Samurai Spirits - Amakusa Kourin ~ Samurai Shodown IV - Amakusa's Revenge (World) (En,Ja,Es,Pt)";
    cd.tracks = {
        {8, 6402144u, 0x9472acffu},
        {10, 4846296u, 0x913458b0u},
        {14, 6508572u, 0x0ebb9419u},
        {20, 6526800u, 0x7b3edc53u},
        {22, 706188u, 0x830007b8u},
        {26, 4726344u, 0xa283cd02u},
        {28, 6539736u, 0x70c788adu},
        {29, 6395088u, 0xe307064eu},
        {33, 6395088u, 0x17e61f8cu},
        {34, 6395088u, 0x1b6a7cbfu},
        {39, 5640096u, 0x059e855bu},
        {40, 1861608u, 0xf485df21u},
        {41, 6114612u, 0x0aae13c2u},
        {42, 770868u, 0x8089f8d3u},
        {45, 3142860u, 0xee66a1efu},
        {47, 513912u, 0x9868a073u},
        {48, 3343368u, 0x492eccc0u},
    };
    cd.songs = {
        {0x21, 48, true},
        {0x22, 10, false},
        {0x23, 20, false},
        {0x24, 28, false},
        {0x25, 29, false},
        {0x26, 33, false},
        {0x27, 8, false},
        {0x28, 34, false},
        {0x29, 47, true},
        {0x2C, 22, true},
        {0x2D, 45, false},
        {0x2E, 40, true},
        {0x2F, 42, true},
        {0x30, 14, false},
        {0x31, 26, false},
        {0x32, 39, false},
        {0x33, 41, false},
    };
    cd.volume = 76;
    return cd;
}

} // namespace neogecomp
