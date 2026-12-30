// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// 3 Count Bout: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for
// a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD plays a
// looped track to its end and starts it again. 13 go back to an earlier part before the end, to the sample, and loop
// there (`loops`); the others start again, as on the CD. 3 songs the cartridge repeats are played once on the CD,
// long enough for a fight or a screen; here they repeat. Commands 24, 40: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Fire Suplex ~ 3 Count Bout (World) (En,Ja)";
    cd.tracks = {
        {2, 589176u, 0x6c2ed717u},
        {3, 5307288u, 0xad04e5bcu},
        {4, 1957452u, 0xd560bc8au},
        {5, 1940400u, 0xa7fe0a63u},
        {6, 1940400u, 0xad9a7933u},
        {7, 1940988u, 0x5545e46bu},
        {8, 1940400u, 0x02fe05cdu},
        {9, 1940988u, 0x13154c98u},
        {10, 1940988u, 0xde704b7cu},
        {11, 1940988u, 0xd0f94ed4u},
        {12, 1940400u, 0x0601d406u},
        {13, 1940400u, 0x657842dfu},
        {14, 9891924u, 0x783f7e2cu},
        {15, 9860760u, 0x0f18ca35u},
        {16, 9861348u, 0x6ae93389u},
        {17, 9858408u, 0x1d241b54u},
        {18, 9861936u, 0x8725346cu},
        {19, 9859584u, 0xa27a2e69u},
        {20, 1764588u, 0x99c0b5f6u},
        {21, 1764588u, 0xd1d0eaa5u},
        {22, 578004u, 0x6472e9cbu},
        {23, 712068u, 0xe2c3ddbau},
        {24, 4138344u, 0xe0e17016u},
        {25, 781452u, 0x783494c9u},
        {26, 3188136u, 0x0efaf56au},
        {27, 4842768u, 0xa4d5d4d1u},
    };
    cd.songs = {
        {0x21, 26, false},
        {0x22, 14, false},
        {0x23, 17, false},
        {0x25, 20, false},
        {0x26, 16, false},
        {0x27, 18, false},
        {0x28, 27, false},
        {0x29, 22, true},
        {0x2A, 21, false},
        {0x2B, 4, false},
        {0x2C, 5, false},
        {0x2D, 6, false},
        {0x2E, 7, false},
        {0x2F, 8, false},
        {0x30, 9, false},
        {0x31, 10, false},
        {0x32, 15, false},
        {0x33, 19, false},
        {0x34, 2, true},
        {0x35, 3, false},
        {0x36, 11, false},
        {0x37, 12, false},
        {0x38, 13, false},
        {0x39, 23, true},
        {0x41, 24, false},
        {0x42, 25, true},
    };
    cd.loops = {
        {3, 1825914u, 4145400u, Join::Copy, 0},
        {5, 486458u, 1102500u, Join::Copy, 0},
        {6, 162716u, 1278900u, Join::Copy, 0},
        {7, 582499u, 1234800u, Join::Copy, 0},
        {9, 363795u, 1146600u, Join::Copy, 0},
        {13, 509978u, 1234800u, Join::Copy, 0},
        {14, 6776261u, 9172800u, Join::Copy, 0},
        {15, 1063966u, 8731800u, Join::Copy, 0},
        {17, 503263u, 9084600u, Join::Copy, 0},
        {20, 329419u, 1102500u, Join::Copy, 0},
        {21, 426625u, 970200u, Join::Copy, 0},
        {24, 250513u, 3087000u, Join::Copy, 0},
        {26, 528462u, 2557800u, Join::Copy, 0},
    };
    cd.volume = 77;
    return cd;
}

} // namespace neogecomp
