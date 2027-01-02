// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Blue's Journey: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD. 6 songs the cartridge
// repeats are played once on the CD, long enough for a fight or a screen; here they repeat.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Raguy ~ Blue's Journey (Japan) (En,Ja)";
    cd.tracks = {
        {2, 4609332u, 0x39c42a79u},
        {3, 863772u, 0x132aefaau},
        {4, 1632288u, 0x3c74bf6au},
        {5, 1764588u, 0x61de4267u},
        {6, 2161488u, 0x1d39201fu},
        {7, 2673048u, 0xd09ab1b8u},
        {8, 1191288u, 0x44a976f6u},
        {9, 515088u, 0xeb885310u},
        {10, 647388u, 0xe4f7b7ebu},
        {11, 3599148u, 0x885800e9u},
        {12, 4392948u, 0xadd706abu},
        {13, 778512u, 0xe252d085u},
        {14, 1191288u, 0x3c97d621u},
        {15, 662088u, 0xb09606c1u},
        {16, 3096408u, 0xf9d80285u},
        {17, 2778300u, 0xb840b74eu},
        {18, 3228708u, 0x3b494497u},
        {19, 970788u, 0x0966b8f8u},
        {20, 2857680u, 0x1cb51af1u},
        {21, 602700u, 0xec491dbcu},
        {22, 2339652u, 0x8a4906bau},
        {23, 9314508u, 0xa7085e18u},
        {24, 10468752u, 0x74a1ec41u},
        {25, 8675352u, 0xf72a6fb2u},
        {26, 8202600u, 0x1ea454d1u},
        {27, 7716912u, 0x8103ccecu},
        {28, 7699860u, 0x1952308cu},
        {29, 9915444u, 0x23b8c649u},
        {30, 8282568u, 0x8c2e4787u},
        {31, 7671048u, 0xfe375783u},
        {32, 3951948u, 0x9df9a60cu},
    };
    cd.songs = {
        {0x04, 23, false},
        {0x05, 24, false},
        {0x06, 4, true},
        {0x07, 25, false},
        {0x08, 26, false},
        {0x09, 5, true},
        {0x0A, 27, false},
        {0x0B, 6, false},
        {0x0C, 28, false},
        {0x0D, 22, false},
        {0x0E, 7, false},
        {0x0F, 2, false},
        {0x10, 8, true},
        {0x11, 29, false},
        {0x12, 9, true},
        {0x13, 10, true},
        {0x14, 19, true},
        {0x15, 3, true},
        {0x16, 11, false},
        {0x17, 12, false},
        {0x19, 13, true},
        {0x1A, 20, false},
        {0x1B, 14, true},
        {0x1C, 15, true},
        {0x1D, 16, false},
        {0x1E, 17, false},
        {0x1F, 18, false},
        {0x20, 30, false},
        {0x21, 31, false},
        {0x22, 21, true},
        {0x23, 32, false},
    };
    cd.volume = 60;
    return cd;
}

} // namespace neogecomp
