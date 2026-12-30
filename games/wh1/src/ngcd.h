// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// World Heroes: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program has four bytes a music command, the track and how it is played (80, 84:
// looped; 81, 85: once) first. A looped track plays to its end and starts again, as on the CD.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "World Heroes (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1360044u, 0xb0cdd4c6u},
        {3, 9488556u, 0xfd310509u},
        {4, 9452100u, 0x9ef0865bu},
        {5, 9434460u, 0xcc830240u},
        {6, 9620268u, 0xa3440e73u},
        {7, 9444456u, 0x34fc70fau},
        {8, 9199848u, 0xa471386fu},
        {9, 9072840u, 0x11c5676bu},
        {10, 9068136u, 0xc645ced6u},
        {11, 9971304u, 0x87aa1a03u},
        {12, 9466800u, 0x40ebc952u},
        {13, 829668u, 0x522536ddu},
        {14, 2474892u, 0x6648a3cau},
        {15, 792624u, 0x457deff1u},
        {17, 839076u, 0xecdc1a41u},
        {18, 1138368u, 0x6b54ef30u},
        {19, 1158360u, 0x5aee9774u},
        {20, 1138368u, 0x51d65ac7u},
        {21, 1171296u, 0x124dd300u},
        {22, 1184820u, 0xde1f0375u},
        {23, 1182468u, 0x6a27a693u},
        {24, 1160124u, 0x1674d924u},
        {25, 1152480u, 0x10eedf65u},
        {28, 1940988u, 0xe85bfe70u},
        {29, 5088552u, 0x2b310a03u},
        {30, 2063880u, 0x5c7261e6u},
        {31, 3360420u, 0x3d50e8f7u},
        {32, 3662652u, 0xf516f55bu},
        {33, 5772984u, 0x4ea2b5bfu},
        {34, 4499376u, 0xd413f780u},
        {35, 4445280u, 0x5342ee03u},
        {36, 5414304u, 0xfa10ad7bu},
    };
    cd.songs = {
        {0x04, 8, false},
        {0x05, 5, false},
        {0x06, 6, false},
        {0x07, 18, false},
        {0x08, 25, false},
        {0x09, 19, false},
        {0x0A, 4, false},
        {0x0B, 3, false},
        {0x0C, 7, false},
        {0x0D, 24, false},
        {0x0E, 23, false},
        {0x0F, 11, false},
        {0x10, 10, false},
        {0x11, 9, false},
        {0x12, 12, false},
        {0x13, 36, false},
        {0x14, 20, false},
        {0x15, 32, false},
        {0x16, 31, false},
        {0x17, 2, true},
        {0x18, 17, true},
        {0x19, 15, true},
        {0x1A, 30, false},
        {0x1B, 29, false},
        {0x1C, 35, false},
        {0x1D, 28, false},
        {0x1E, 34, false},
        {0x1F, 21, false},
        {0x20, 22, false},
        {0x21, 13, true},
        {0x22, 14, false},
        {0x23, 33, false},
    };
    cd.volume = 43;
    return cd;
}

} // namespace neogecomp
