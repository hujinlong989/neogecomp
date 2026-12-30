// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters '96: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program keeps the cartridge's table of command
// types, with a type of its own for a command that plays a track, and two bytes a command after it: how (looped or
// once) and the track. The CD plays a looped track to its end and starts it again. 8 go back to an earlier part
// before the end, to the sample, and loop there (`loops`); the others start again, as on the CD.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "King of Fighters '96, The (World) (En,Ja)";
    cd.tracks = {
        {2, 2029188u, 0x9b8db373u},
        {3, 5733588u, 0xef3443ecu},
        {4, 3960768u, 0xa28bd18au},
        {5, 5733000u, 0xf9a3bf07u},
        {6, 4171860u, 0x256a4dc6u},
        {7, 5733000u, 0xda20ee59u},
        {8, 4211256u, 0x42885d46u},
        {10, 5733588u, 0x6d68d00fu},
        {11, 4444104u, 0x624c33a9u},
        {12, 5755932u, 0xec3fff6fu},
        {13, 4193028u, 0x73cfa362u},
        {14, 5735352u, 0xb3e6d717u},
        {15, 4621680u, 0xc429274au},
        {16, 2518404u, 0x099fc524u},
        {17, 758520u, 0x5e46a395u},
        {18, 1815156u, 0xae69da62u},
        {19, 539784u, 0xa780c6c8u},
        {20, 5733000u, 0x0d6f989au},
        {21, 4223016u, 0x069852a9u},
        {22, 5735352u, 0x74c91201u},
        {23, 4290048u, 0x90263d49u},
        {24, 5734176u, 0xe4f6b2c9u},
        {25, 4145988u, 0xa7ab37f5u},
        {26, 5733588u, 0xeb9ca60eu},
        {27, 4145988u, 0x79ac4b6eu},
        {28, 6039936u, 0xdf711bb1u},
        {29, 4101888u, 0x40d475c4u},
        {30, 3583272u, 0xdd340312u},
        {32, 6222216u, 0x75a53d31u},
        {33, 4145400u, 0xc61e5b8bu},
        {34, 4821012u, 0x47c704d0u},
        {35, 5733000u, 0x70b904d2u},
        {36, 4145988u, 0x68646217u},
        {37, 4547004u, 0xd8e37fd6u},
        {38, 4413528u, 0xca3a3ad4u},
        {39, 4451160u, 0x3a5236d1u},
        {40, 4259472u, 0x528cad45u},
        {41, 5583060u, 0x19190a5au},
        {42, 6535032u, 0x65f252f7u},
    };
    cd.songs = {
        {0x21, 3, false},
        {0x22, 5, false},
        {0x23, 7, false},
        {0x24, 10, false},
        {0x25, 12, false},
        {0x26, 14, false},
        {0x27, 20, false},
        {0x28, 22, false},
        {0x29, 24, false},
        {0x2A, 26, false},
        {0x2B, 28, false},
        {0x2C, 32, false},
        {0x2D, 35, false},
        {0x2E, 41, false},
        {0x31, 4, false},
        {0x32, 6, false},
        {0x33, 8, false},
        {0x34, 11, false},
        {0x35, 13, false},
        {0x36, 15, false},
        {0x37, 21, false},
        {0x38, 23, false},
        {0x39, 25, false},
        {0x3A, 27, false},
        {0x3B, 29, false},
        {0x3C, 33, false},
        {0x3D, 36, false},
        {0x40, 2, true},
        {0x41, 18, false},
        {0x42, 17, true},
        {0x43, 30, false},
        {0x44, 34, false},
        {0x45, 37, false},
        {0x46, 16, false},
        {0x47, 38, true},
        {0x48, 39, false},
        {0x49, 40, true},
        {0x4B, 42, true},
        {0x4C, 19, true},
        {0x51, 42, false},
        {0x52, 38, false},
        {0x53, 40, false},
    };
    cd.loops = {
        {7, 1311680u, 4233600u, Join::Copy, 0},
        {16, 465924u, 1719900u, Join::Copy, 0},
        {24, 374675u, 4806900u, Join::Copy, 0},
        {33, 207955u, 3395700u, Join::Copy, 0},
        {34, 1471932u, 4189500u, Join::Copy, 0},
        {38, 1305450u, 2998800u, Join::Copy, 0},
        {39, 1352107u, 3748500u, Join::Copy, 0},
        {40, 705372u, 2822400u, Join::Copy, 0},
    };
    cd.volume = 94;
    return cd;
}

} // namespace neogecomp
