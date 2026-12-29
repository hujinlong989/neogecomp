// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters '98: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc (NG+ has no table for this game): the CD's sound program (KF98.Z80) keeps the cartridge's
// table of command types at 3038, with 6 for a command that plays a track, and from 329E two bytes a command, 04 (looped)
// or 05 (once) and the track. The CD plays a looped track to its end, a fade-out, and starts it again. Eight of them
// go back to an earlier part before they fade, to the sample: these loop there (`loops`), with no fade. The others never
// repeat themselves, and are played again from their start, as the CD does. Commands 22, 2E, 2F and 50 to 56 are the
// board's on the CD too, or have no track.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "King of Fighters '98, The - Dream Match Never Ends ~ The King of Fighters '98 - The Slugfest (Japan) (En,Ja)";
    cd.tracks = {
        {2, 534492u, 0x52524ba5u},
        {3, 788508u, 0xd75c2955u},
        {4, 643272u, 0x9236f52bu},
        {5, 2206764u, 0x4c38632au},
        {6, 2253216u, 0x05084f3bu},
        {7, 2873556u, 0x4902bc0cu},
        {8, 2008020u, 0x747723afu},
        {9, 1330644u, 0x71eac80bu},
        {10, 5868240u, 0x2b2daa1du},
        {11, 1191876u, 0xb6fd36bfu},
        {12, 1953336u, 0xa2d3e0b5u},
        {13, 5624220u, 0x5be50760u},
        {14, 4975656u, 0x3bc22538u},
        {15, 5489568u, 0x24e72d38u},
        {16, 5262600u, 0xdf0a068fu},
        {17, 5486628u, 0xb81cddfdu},
        {18, 5653032u, 0x90e9f1f9u},
        {19, 6069336u, 0xd6bca402u},
        {20, 5486628u, 0x6985021au},
        {21, 5230260u, 0xd0d1eca9u},
        {22, 5132652u, 0x0a10d800u},
        {23, 5134416u, 0xda6fbb2fu},
        {24, 4935672u, 0x6f0513b1u},
        {25, 497448u, 0xed15d33fu},
        {26, 5751228u, 0x7a894795u},
        {27, 5048568u, 0x577d53b0u},
        {28, 5842368u, 0xa76d532cu},
        {29, 5664792u, 0xf267b519u},
        {30, 5700072u, 0x82edc112u},
        {31, 5901168u, 0xa6cf9dbbu},
        {32, 4841004u, 0xc37daf35u},
        {33, 5930568u, 0x2ca55fd1u},
        {34, 3934308u, 0xdbe76acau},
        {35, 5866476u, 0xc306c6c1u},
        {36, 5156760u, 0xc8b30a68u},
        {37, 5787684u, 0x92d194ceu},
        {38, 5688900u, 0xad2faf6du},
        {39, 2439612u, 0xa6e8f1adu},
        {40, 3057012u, 0xe0466f0cu},
    };
    cd.songs = {
        {0x21, 39, true},
        {0x23, 5, false},
        {0x24, 3, true},
        {0x25, 6, false},
        {0x26, 11, true},
        {0x27, 25, true},
        {0x28, 40, false},
        {0x29, 8, true},
        {0x2A, 10, false},
        {0x2B, 12, false},
        {0x2C, 2, true},
        {0x2D, 9, true},
        {0x30, 13, false},
        {0x31, 15, false},
        {0x32, 16, false},
        {0x33, 17, false},
        {0x34, 18, false},
        {0x35, 19, false},
        {0x36, 20, false},
        {0x37, 21, false},
        {0x38, 26, false},
        {0x39, 28, false},
        {0x3A, 29, false},
        {0x3B, 35, false},
        {0x3C, 22, false},
        {0x3D, 23, false},
        {0x3E, 24, false},
        {0x3F, 37, false},
        {0x40, 30, false},
        {0x41, 31, false},
        {0x42, 36, false},
        {0x43, 32, false},
        {0x44, 33, false},
        {0x45, 34, false},
        {0x46, 38, false},
        {0x47, 14, false},
        {0x48, 27, false},
        {0x49, 4, true},
        {0x4A, 7, false},
        {0x4B, 39, true},
    };
    cd.loops = {
        {28, 397532u, 4630500u, Join::Copy, 0},
        {29, 1830031u, 4410000u, Join::Copy, 0},
        {30, 336052u, 4851000u, Join::Copy, 0},
        {31, 40759u, 4851000u, Join::Copy, 0},
        {32, 574694u, 4145400u, Join::Copy, 0},
        {35, 747931u, 3969000u, Join::Copy, 0},
        {36, 882170u, 3528000u, Join::Copy, 0},
        {37, 970307u, 4498200u, Join::Copy, 0},
    };
    cd.volume = 92;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
