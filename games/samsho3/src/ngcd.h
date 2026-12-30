// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Samurai Shodown III: Blades of Blood: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program keeps the cartridge's table of command
// types, with a type of its own for a command that plays a track, and two bytes a command after it: how (looped or
// once) and the track. The CD plays a looped track to its end and starts it again. 14 go back to an earlier part
// before the end, to the sample, and loop there (`loops`); the others start again, as on the CD. 17 songs the
// cartridge repeats are played once on the CD, long enough for a fight or a screen; here they repeat. Commands 3D,
// 3F, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Samurai Spirits - Zankurou Musouken ~ Samurai Shodown III (World) (En,Ja,Es,Pt)";
    cd.tracks = {
        {2, 1594068u, 0xcb8e02c8u},
        {3, 8194368u, 0xc4b6fde8u},
        {4, 8182608u, 0x2dddc9dfu},
        {5, 1059576u, 0x510134a1u},
        {7, 8054424u, 0x16f8979eu},
        {8, 8117928u, 0xd73fcc0au},
        {9, 2208528u, 0x4c213fe4u},
        {10, 652092u, 0xf20343e8u},
        {11, 1059576u, 0x510134a1u},
        {12, 720888u, 0x3b5c0fe1u},
        {13, 917280u, 0xf5455260u},
        {14, 565068u, 0x69c7fb55u},
        {15, 1422372u, 0xa154ba3eu},
        {16, 1940400u, 0x4892ac59u},
        {17, 8121456u, 0xc4445bd3u},
        {18, 8321376u, 0x1942157fu},
        {21, 8193192u, 0xef90b843u},
        {22, 8149092u, 0x5aa7b455u},
        {25, 8110872u, 0x5710a5ffu},
        {26, 8174964u, 0x8ada5a97u},
        {29, 8239056u, 0x2aa843cbu},
        {30, 8190840u, 0x1eb320f8u},
        {33, 8053836u, 0x067e03e9u},
        {34, 1932756u, 0xa8cfa8afu},
        {36, 941388u, 0x720b6759u},
        {37, 8184372u, 0x274d76dfu},
        {38, 634452u, 0xd3ab9113u},
        {39, 3492720u, 0xa84cd1adu},
        {40, 4063668u, 0x0a941cb1u},
        {41, 11062044u, 0xc672bf62u},
    };
    cd.songs = {
        {0x21, 3, false},
        {0x22, 4, false},
        {0x23, 7, false},
        {0x24, 8, false},
        {0x25, 18, false},
        {0x26, 21, false},
        {0x27, 22, false},
        {0x28, 25, false},
        {0x29, 26, false},
        {0x2A, 29, false},
        {0x2B, 30, false},
        {0x2C, 17, false},
        {0x2D, 33, false},
        {0x2E, 37, false},
        {0x2F, 39, false},
        {0x30, 9, false},
        {0x31, 10, true},
        {0x32, 11, true},
        {0x33, 13, true},
        {0x34, 12, true},
        {0x35, 15, true},
        {0x36, 34, true},
        {0x37, 16, true},
        {0x38, 38, true},
        {0x39, 5, true},
        {0x3A, 36, true},
        {0x3B, 41, false},
        {0x3C, 2, true},
        {0x3E, 14, true},
        {0x40, 40, true},
    };
    cd.loops = {
        {3, 567545u, 7452900u, Join::Copy, 0},
        {7, 2599782u, 5733000u, Join::Copy, 0},
        {8, 662736u, 5115600u, Join::Copy, 0},
        {17, 610448u, 4542300u, Join::Copy, 0},
        {18, 3405699u, 7408800u, Join::Copy, 0},
        {21, 250210u, 7452900u, Join::Copy, 0},
        {22, 577029u, 5115600u, Join::Copy, 0},
        {25, 1142638u, 4895100u, Join::Copy, 0},
        {26, 518318u, 6879600u, Join::Copy, 0},
        {29, 835800u, 7276500u, Join::Copy, 0},
        {30, 1204084u, 4674600u, Join::Copy, 0},
        {33, 1309846u, 5821200u, Join::Copy, 0},
        {37, 574474u, 5159700u, Join::Copy, 0},
        {41, 3075587u, 7144200u, Join::Copy, 0},
    };
    cd.volume = 85;
    return cd;
}

} // namespace neogecomp
