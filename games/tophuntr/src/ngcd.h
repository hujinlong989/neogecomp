// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Top Hunter: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked out
// from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for a
// command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD plays a
// looped track to its end and starts it again. 10 go back to an earlier part before the end, to the sample, and loop
// there (`loops`); the others start again, as on the CD. 3 songs the cartridge repeats are played once on the CD,
// long enough for a fight or a screen; here they repeat. Commands 25, 50, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Top Hunter - Roddy & Cathy (World) (En,Ja)";
    cd.tracks = {
        {2, 1210692u, 0x4cff7d7cu},
        {3, 1591128u, 0x74a9460au},
        {4, 2773596u, 0xae94d8ebu},
        {5, 6957804u, 0xc492ba7du},
        {6, 4658724u, 0x018948a6u},
        {7, 3877860u, 0x0f2bce40u},
        {8, 3830232u, 0xed8f583du},
        {9, 6579132u, 0x0d8924b2u},
        {10, 2943528u, 0x09b46b0fu},
        {11, 4503492u, 0xfb93953au},
        {12, 6047580u, 0xb0cf4f0du},
        {13, 7993860u, 0x8f199a21u},
        {14, 4592280u, 0x7d0f010du},
        {15, 5330808u, 0x9c1366b5u},
        {16, 5304936u, 0xa95b7065u},
        {17, 6460944u, 0xcc9b4ef3u},
        {18, 4113060u, 0xda23fd14u},
        {19, 4187736u, 0x55b77130u},
        {20, 5743584u, 0xc0c99655u},
        {21, 9737868u, 0x4035063eu},
        {22, 983724u, 0xf9f4018au},
        {23, 917280u, 0x294ff51du},
        {24, 9720816u, 0xff80b5f7u},
        {25, 570948u, 0xd6dff509u},
        {26, 619752u, 0xe2553579u},
        {27, 633276u, 0x9fee14efu},
        {28, 1117788u, 0xddec7cd0u},
        {29, 2207940u, 0xc885ce89u},
        {30, 784392u, 0x0c7db561u},
        {31, 4660488u, 0x528a6ac5u},
        {32, 4783968u, 0x81d76beeu},
        {33, 3901968u, 0xbffc57b0u},
        {34, 4119528u, 0xcc752a72u},
        {35, 4948020u, 0x490630dau},
        {37, 659736u, 0x2bb47bf0u},
    };
    cd.songs = {
        {0x21, 2, true},
        {0x22, 3, false},
        {0x23, 4, false},
        {0x24, 5, false},
        {0x28, 6, false},
        {0x2A, 7, false},
        {0x2C, 8, false},
        {0x2D, 9, false},
        {0x2E, 10, false},
        {0x2F, 11, false},
        {0x30, 12, false},
        {0x31, 13, false},
        {0x32, 14, false},
        {0x33, 15, false},
        {0x34, 16, false},
        {0x35, 17, false},
        {0x36, 18, false},
        {0x37, 19, false},
        {0x38, 20, false},
        {0x39, 21, false},
        {0x3A, 22, true},
        {0x3B, 23, true},
        {0x3C, 24, false},
        {0x3D, 24, false},
        {0x3E, 25, true},
        {0x3F, 37, true},
        {0x40, 26, true},
        {0x41, 27, true},
        {0x42, 28, false},
        {0x43, 29, false},
        {0x44, 30, true},
        {0x45, 31, false},
        {0x46, 31, false},
        {0x49, 21, false},
        {0x4A, 32, false},
        {0x4B, 33, false},
        {0x4C, 34, false},
        {0x4D, 35, false},
    };
    cd.loops = {
        {6, 505861u, 3351600u, Join::Copy, 0},
        {7, 357214u, 2690100u, Join::Copy, 0},
        {10, 394127u, 2160900u, Join::Copy, 0},
        {11, 439532u, 3219300u, Join::Copy, 0},
        {14, 1762262u, 3175200u, Join::Copy, 0},
        {15, 609572u, 3969000u, Join::Copy, 0},
        {16, 854056u, 3969000u, Join::Copy, 0},
        {21, 776534u, 6791400u, Join::Copy, 0},
        {24, 1053081u, 7849800u, Join::Copy, 0},
        {32, 636596u, 3483900u, Join::Copy, 0},
    };
    cd.volume = 102;
    return cd;
}

} // namespace neogecomp
