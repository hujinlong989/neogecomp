// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aggressors of Dark Kombat: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack;
// port/ngcd_soundtrack.h). Worked out from the disc: the CD's sound program has four bytes a music command, the track
// and how it is played (80, 84: looped; 81, 85: once) first. A looped track plays to its end and starts again, as on
// the CD. 9 songs the cartridge repeats are played once on the CD, long enough for a fight or a screen; here they
// repeat. Commands 05, 16, 18, 1C, 1E, 1F, 22, 23, 30, 31, 33, 35, 37, 38, 3C, 3F, 44, 47, 48, 4C, 50: no track, the
// board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Tsuukai Gangan Koushinkyoku ~ Aggressors of Dark Kombat (World) (En,Ja)";
    cd.tracks = {
        {2, 1366512u, 0xfdf7856cu},
        {3, 791448u, 0xc4e2bd20u},
        {4, 1499988u, 0x78b65713u},
        {5, 3042900u, 0xb4dbbdc9u},
        {6, 1541148u, 0xb2acc712u},
        {7, 2026836u, 0xce971de9u},
        {8, 792624u, 0x31b65de6u},
        {9, 1058400u, 0x0e73d391u},
        {10, 6005832u, 0xe2ec7c3cu},
        {11, 5977608u, 0xae622b9fu},
        {12, 1938048u, 0xdfa796fbu},
        {13, 6218100u, 0x9bc36b6du},
        {14, 6322176u, 0xf412949eu},
        {15, 1101324u, 0x9a604a10u},
        {16, 6007008u, 0x553a18ddu},
        {17, 5923512u, 0x6b0526f1u},
        {18, 923160u, 0x346992c5u},
        {19, 4233600u, 0x1aacca81u},
        {20, 5504268u, 0x81bef3d8u},
        {21, 792624u, 0x3f7e8b17u},
        {22, 1058400u, 0xae131429u},
        {23, 1543500u, 0xd284fc23u},
        {24, 1541148u, 0x10263cb4u},
        {25, 1587600u, 0x7f210b05u},
        {26, 1056636u, 0x88bf957bu},
        {27, 6482112u, 0x73059d78u},
        {28, 6002892u, 0x0b8fb4efu},
        {29, 1014888u, 0xe26d92f8u},
        {30, 6059340u, 0x318d462au},
        {31, 5900580u, 0x5c3bdb12u},
        {32, 1117788u, 0x1c983a33u},
        {33, 5292588u, 0xbb378a70u},
        {34, 5977608u, 0x7221c97du},
        {35, 2160900u, 0xb5384c36u},
        {36, 6216336u, 0x3c7ebe7cu},
        {37, 6271020u, 0x40c45685u},
        {38, 7512876u, 0x15404703u},
        {39, 6480936u, 0x9ce338afu},
        {40, 7776888u, 0x48276d1fu},
        {41, 7221228u, 0xb29258f7u},
        {42, 3728508u, 0x5162639du},
        {43, 6586188u, 0x6d4182ceu},
        {44, 6139308u, 0xf07e83d6u},
        {45, 8149680u, 0xb826b1e8u},
    };
    cd.songs = {
        {0x04, 16, false},
        {0x06, 15, true},
        {0x07, 22, true},
        {0x08, 17, false},
        {0x09, 41, false},
        {0x0A, 13, false},
        {0x0B, 36, false},
        {0x0C, 12, true},
        {0x0D, 35, true},
        {0x0E, 45, false},
        {0x0F, 39, false},
        {0x10, 21, true},
        {0x11, 8, true},
        {0x12, 9, true},
        {0x13, 7, true},
        {0x14, 10, false},
        {0x15, 11, false},
        {0x17, 23, true},
        {0x19, 30, false},
        {0x1A, 29, true},
        {0x1B, 31, false},
        {0x1D, 43, false},
        {0x20, 14, false},
        {0x21, 37, false},
        {0x24, 6, true},
        {0x25, 24, true},
        {0x26, 25, true},
        {0x27, 3, true},
        {0x2B, 33, false},
        {0x2C, 34, false},
        {0x2E, 20, false},
        {0x2F, 42, false},
        {0x32, 26, true},
        {0x34, 28, false},
        {0x36, 18, true},
        {0x39, 32, true},
        {0x3A, 5, false},
        {0x3B, 2, false},
        {0x3D, 4, true},
        {0x3E, 27, false},
        {0x40, 38, false},
        {0x41, 44, false},
        {0x42, 40, false},
        {0x43, 19, false},
    };
    cd.volume = 43;
    return cd;
}

} // namespace neogecomp
