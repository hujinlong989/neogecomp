// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Art of Fighting 2: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its
// own for a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD
// plays a looped track to its end and starts it again. 14 go back to an earlier part before the end, to the sample,
// and loop there (`loops`); the others start again, as on the CD. 2 songs the cartridge repeats are played once on
// the CD, long enough for a fight or a screen; here they repeat. Commands 20, 36, 44, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Ryuuko no Ken 2 ~ Art of Fighting 2 (World) (En,Ja,Es)";
    cd.tracks = {
        {2, 2350824u, 0x61260d89u},
        {3, 1795164u, 0x651d2b1du},
        {4, 1441776u, 0x11f6636fu},
        {5, 503328u, 0xee68f298u},
        {6, 1736952u, 0xbc690008u},
        {7, 1652280u, 0x40f9a13du},
        {8, 2115036u, 0x5e339276u},
        {9, 2236752u, 0xfa4ff5fdu},
        {10, 2206176u, 0xd36a7137u},
        {11, 579180u, 0x041b605fu},
        {12, 620340u, 0x07cb0794u},
        {13, 969024u, 0x4c6f2cabu},
        {14, 640332u, 0x69cdf600u},
        {15, 8868804u, 0x041f0cd7u},
        {16, 1839264u, 0x70051dfcu},
        {17, 9132816u, 0x7bb1d5bau},
        {18, 9573228u, 0x4d1b200eu},
        {19, 9077544u, 0xfe8ff60eu},
        {20, 7807464u, 0x3b7c6184u},
        {21, 1519392u, 0xb7df9063u},
        {22, 9015804u, 0x37e00c2fu},
        {23, 8682408u, 0xd2b3cf5du},
        {24, 9629088u, 0x5615c083u},
        {25, 8042076u, 0x9a575430u},
        {26, 10391136u, 0xfde92523u},
        {27, 8966412u, 0x8e0cb0a1u},
        {28, 9787260u, 0xc00d5c57u},
        {29, 1829856u, 0xe30f3c87u},
        {30, 9676128u, 0xd2ba95a4u},
        {31, 1792812u, 0x425d5e3au},
        {32, 1975092u, 0x03077a51u},
        {33, 1472940u, 0x275a9888u},
        {34, 1646400u, 0x65ce3f9cu},
        {35, 1579956u, 0x5df907fcu},
        {36, 1713432u, 0x66a49903u},
        {37, 1614648u, 0x942a28a3u},
        {38, 1868664u, 0x9968a2dbu},
        {40, 7658112u, 0x4d1143f0u},
    };
    cd.songs = {
        {0x21, 28, false},
        {0x22, 19, false},
        {0x23, 25, false},
        {0x24, 23, false},
        {0x25, 24, false},
        {0x26, 15, false},
        {0x27, 26, false},
        {0x28, 17, false},
        {0x29, 2, false},
        {0x2A, 40, false},
        {0x2B, 9, false},
        {0x2C, 10, false},
        {0x2D, 11, true},
        {0x2E, 12, true},
        {0x2F, 14, true},
        {0x30, 18, false},
        {0x31, 20, false},
        {0x32, 7, false},
        {0x33, 5, true},
        {0x34, 32, false},
        {0x35, 31, false},
        {0x40, 4, false},
        {0x41, 3, false},
        {0x42, 13, true},
        {0x43, 8, false},
        {0x45, 16, true},
        {0x46, 21, true},
        {0x47, 38, false},
        {0x48, 33, false},
        {0x49, 34, false},
        {0x4A, 36, false},
        {0x4B, 37, false},
        {0x4C, 35, false},
        {0x4D, 29, false},
        {0x4E, 6, false},
        {0x50, 22, false},
        {0x51, 27, false},
        {0x52, 30, false},
    };
    cd.loops = {
        {3, 297324u, 970200u, Join::Copy, 0},
        {8, 127282u, 1190700u, Join::Copy, 0},
        {9, 200996u, 1543500u, Join::Copy, 0},
        {10, 441078u, 1587600u, Join::Copy, 0},
        {15, 2452408u, 5777100u, Join::Copy, 0},
        {17, 2673850u, 8114400u, Join::Copy, 0},
        {18, 2546061u, 6174000u, Join::Copy, 0},
        {22, 1749286u, 5468400u, Join::Copy, 0},
        {24, 2128016u, 7673400u, Join::Copy, 0},
        {25, 849953u, 4498200u, Join::Copy, 0},
        {27, 3708675u, 7982100u, Join::Copy, 0},
        {28, 2744856u, 7629300u, Join::Copy, 0},
        {29, 479393u, 1190700u, Join::Copy, 0},
        {30, 1794375u, 7188300u, Join::Copy, 0},
    };
    cd.volume = 98;
    return cd;
}

} // namespace neogecomp
