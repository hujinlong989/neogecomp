// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Real Bout Fatal Fury 2: The Newcomers: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program keeps the cartridge's table of command
// types, with a type of its own for a command that plays a track, and two bytes a command after it: how (looped or
// once) and the track. The CD plays a looped track to its end and starts it again. 11 go back to an earlier part
// before the end, to the sample, and loop there (`loops`); the others start again, as on the CD.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Real Bout Garou Densetsu 2 - The Newcomers ~ Real Bout Fatal Fury 2 - The Newcomers (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1773996u, 0xd285ce42u},
        {3, 3399228u, 0xcca674b4u},
        {4, 3546816u, 0x387527b4u},
        {5, 1260672u, 0x1795ca03u},
        {6, 621516u, 0xc76d8549u},
        {7, 847308u, 0x74e8f3d5u},
        {8, 939036u, 0xce4ab41du},
        {9, 710892u, 0x914ce8afu},
        {10, 6932520u, 0x17597b2au},
        {11, 7181832u, 0xf9a86997u},
        {12, 6597948u, 0xdafc91c3u},
        {13, 6489168u, 0x6eb47ec1u},
        {14, 7534632u, 0x17ef9e3eu},
        {15, 6459180u, 0x7a52aedbu},
        {16, 6612060u, 0x0def4f15u},
        {17, 692664u, 0xa155239du},
        {18, 683844u, 0x6c763f13u},
        {19, 692076u, 0x1e9206bfu},
        {20, 8097936u, 0xa459cc90u},
        {21, 6610884u, 0x4a4dceb5u},
        {22, 6596772u, 0x7a1118e3u},
        {23, 6482700u, 0x4aa581e9u},
        {24, 7050708u, 0x4ba71808u},
        {25, 6483876u, 0x124edd50u},
        {26, 7018368u, 0x64e8ec0eu},
        {27, 6860196u, 0x29eb6789u},
        {28, 6590892u, 0x632fc730u},
        {29, 7594020u, 0x1f292dccu},
        {30, 7049532u, 0xf4405a40u},
        {31, 4446456u, 0x80c7a188u},
        {32, 6961332u, 0x37434fa1u},
        {33, 6946044u, 0xaa1a4033u},
        {34, 7152432u, 0x340119a4u},
        {35, 3077592u, 0x2821d7fbu},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x23, 5, false},
        {0x24, 3, false},
        {0x25, 4, false},
        {0x26, 17, true},
        {0x27, 18, true},
        {0x28, 7, true},
        {0x29, 9, true},
        {0x2A, 19, true},
        {0x2B, 8, true},
        {0x2D, 6, true},
        {0x2F, 35, true},
        {0x30, 10, false},
        {0x31, 11, false},
        {0x32, 12, false},
        {0x33, 13, false},
        {0x34, 14, false},
        {0x35, 15, false},
        {0x36, 16, false},
        {0x37, 20, false},
        {0x38, 21, false},
        {0x39, 22, false},
        {0x3A, 23, false},
        {0x3B, 24, false},
        {0x3C, 25, false},
        {0x3D, 26, false},
        {0x3E, 27, false},
        {0x3F, 28, false},
        {0x40, 29, false},
        {0x41, 30, false},
        {0x42, 31, false},
        {0x43, 33, false},
        {0x44, 32, false},
        {0x45, 34, false},
    };
    cd.loops = {
        {4, 834341u, 2778300u, Join::Copy, 0},
        {10, 783056u, 4410000u, Join::Copy, 0},
        {13, 1448921u, 4674600u, Join::Copy, 0},
        {14, 1689068u, 4806900u, Join::Copy, 0},
        {15, 1055294u, 5203800u, Join::Copy, 0},
        {16, 3653373u, 5865300u, Join::Copy, 0},
        {21, 615550u, 5512500u, Join::Copy, 0},
        {22, 668231u, 4101300u, Join::Copy, 0},
        {26, 1554322u, 4542300u, Join::Copy, 0},
        {28, 645848u, 5777100u, Join::Copy, 0},
        {30, 971144u, 4057200u, Join::Copy, 0},
    };
    cd.volume = 88;
    return cd;
}

} // namespace neogecomp
