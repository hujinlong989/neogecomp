// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters '99: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc (NG+ has no table for this game): the CD's sound program (KF99.Z80) keeps the cartridge's
// table of command types at 3038, with 6 for a command that plays a track, and from 329E two bytes a command, 04 (looped)
// or 05 (once) and the track. The fights' songs are two tracks each: the song, then the one after it, which goes on from
// the middle of it with the loop's join already played in it. Where that one goes back is the loop, to the sample. A song
// whose own track ends before its loop does goes on in the second (`next`). Commands 3D, 3E and 42 are the board's music
// on the CD too. The other looped tracks are played again from their start, as the CD does.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "King of Fighters '99, The ~ The King of Fighters '99 - Millennium Battle (World) (En,Ja,Es,Pt)";
    cd.tracks = {
        {2, 3265752u, 0x8c3bfdb0u},
        {3, 927864u, 0x885e354fu},
        {4, 2471952u, 0x94ce4922u},
        {5, 2162076u, 0xb2afd959u},
        {6, 4472916u, 0x5b647e5cu},
        {7, 3603852u, 0x5b1c7755u},
        {8, 2736552u, 0xec563c64u},
        {9, 1701672u, 0xaee9c02eu},
        {10, 1522920u, 0x73cf2411u},
        {11, 1358280u, 0x09e77837u},
        {12, 1450008u, 0x9d7fa271u},
        {13, 5303172u, 0x8e55652bu},
        {14, 1856316u, 0xc7b2f883u},
        {15, 2624832u, 0xdc0c603du},
        {16, 1448244u, 0x0c0bf30eu},
        {17, 5646564u, 0x69fbaa96u},
        {19, 5646564u, 0xfaa11175u},
        {21, 5646564u, 0x86e2fe1au},
        {22, 4323564u, 0xfc601b27u},
        {23, 5646564u, 0x945c5bf2u},
        {25, 5665968u, 0xa31175f8u},
        {26, 4324740u, 0xd198a07eu},
        {27, 5647740u, 0xeec11700u},
        {29, 5646564u, 0x036e03a8u},
        {31, 5692428u, 0x9ff49c12u},
        {33, 5647740u, 0x536976a9u},
        {35, 5669496u, 0x50d4c2b5u},
        {36, 4335912u, 0x55b58cecu},
        {37, 5684196u, 0x4e7a68ddu},
        {38, 4327092u, 0xff17e7d7u},
        {39, 5687724u, 0xde599c32u},
        {41, 1297716u, 0x93e68478u},
        {42, 3265752u, 0xe0fa247du},
        {43, 1264788u, 0x29743527u},
    };
    cd.songs = {
        {0x21, 43, true},
        {0x22, 17, false},
        {0x23, 19, false},
        {0x24, 21, false},
        {0x25, 23, false},
        {0x26, 25, false},
        {0x27, 27, false},
        {0x28, 29, false},
        {0x29, 33, false},
        {0x2A, 35, false},
        {0x2B, 13, false},
        {0x2C, 37, false},
        {0x2D, 39, false},
        {0x2E, 31, false},
        {0x30, 4, true},
        {0x31, 5, true},
        {0x32, 6, true},
        {0x33, 7, false},
        {0x34, 15, false},
        {0x35, 11, false},
        {0x36, 14, false},
        {0x37, 10, false},
        {0x38, 42, false},
        {0x39, 2, false},
        {0x3A, 3, true},
        {0x3B, 41, true},
        {0x3C, 12, false},
        {0x3F, 3, true},
        {0x40, 8, false},
        {0x41, 9, true},
        {0x43, 43, true},
        {0x44, 16, false},
        {0x45, 43, true},
        {0x46, 43, true},
    };
    cd.next = {
        {21, 22, 4829266u, 2113579u},
        {25, 26, 4856611u, 1179320u},
        {35, 36, 4863197u, 1535661u},
        {37, 38, 4883090u, 1231462u},
    };
    cd.loops = {
        {7, 1289925u, 2253312u, Join::Copy, 0},
        {8, 529200u, 1491888u, Join::Copy, 0},
        {17, 1367100u, 4737688u, Join::Copy, 0},
        {19, 1675800u, 4933228u, Join::Copy, 0},
        {21, 793800u, 5757708u, Join::Copy, 0},
        {23, 992250u, 4787927u, Join::Copy, 0},
        {25, 1190700u, 5570028u, Join::Copy, 0},
        {27, 1411200u, 3782974u, Join::Copy, 0},
        {29, 1080450u, 5157494u, Join::Copy, 0},
        {31, 606375u, 5078059u, Join::Copy, 0},
        {33, 44100u, 4727235u, Join::Copy, 0},
        {35, 1411200u, 5947365u, Join::Copy, 0},
        {37, 2491650u, 5790850u, Join::Copy, 0},
        {39, 330750u, 3218075u, Join::Copy, 0},
    };
    cd.volume = 92;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
