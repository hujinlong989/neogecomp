// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Samurai Shodown: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its own for
// a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD plays a
// looped track to its end and starts it again. 15 go back to an earlier part before the end, to the sample, and loop
// there (`loops`); the others start again, as on the CD. Commands 35, 54, 5F: no track, the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Samurai Spirits ~ Samurai Shodown (Japan) (En,Ja)";
    cd.tracks = {
        {2, 9508548u, 0x639627fcu},
        {3, 8645364u, 0x882a188cu},
        {4, 8645364u, 0x2e98e2a5u},
        {5, 8580684u, 0xe077855eu},
        {6, 9769620u, 0x224a6ba2u},
        {7, 11380740u, 0x062d4caau},
        {8, 2479596u, 0x0d0d9acau},
        {9, 9900744u, 0xc169fbaeu},
        {10, 8561868u, 0x7ce5628fu},
        {11, 9206316u, 0x8b5dce58u},
        {12, 782040u, 0xfde14e2bu},
        {13, 2727144u, 0x17b71bf5u},
        {14, 1044288u, 0xa2b3ecd3u},
        {15, 987840u, 0x193287eau},
        {16, 11893476u, 0xf209872eu},
        {17, 8913492u, 0x51e00f09u},
        {18, 9515016u, 0xf05711f5u},
        {19, 11098500u, 0xdda58825u},
        {20, 9370368u, 0x9289dff4u},
        {21, 9245712u, 0x43e29572u},
        {22, 3677352u, 0x345a0d28u},
        {23, 10672788u, 0x083e51d2u},
        {24, 1234212u, 0xe21c7d8bu},
        {25, 3083472u, 0x892974f5u},
        {26, 1097208u, 0x961dc651u},
        {27, 899052u, 0xfb40477au},
        {28, 1091916u, 0x3729ec4fu},
        {29, 2203236u, 0x418ab502u},
    };
    cd.songs = {
        {0x21, 2, false},
        {0x22, 3, false},
        {0x23, 4, false},
        {0x24, 5, false},
        {0x25, 6, false},
        {0x26, 7, false},
        {0x27, 8, true},
        {0x28, 9, false},
        {0x29, 10, false},
        {0x2A, 11, false},
        {0x2C, 12, true},
        {0x2D, 13, false},
        {0x2F, 14, true},
        {0x31, 15, true},
        {0x40, 16, false},
        {0x41, 17, false},
        {0x42, 18, false},
        {0x43, 19, false},
        {0x44, 20, false},
        {0x45, 21, false},
        {0x46, 22, true},
        {0x50, 23, false},
        {0x51, 24, true},
        {0x52, 25, false},
        {0x53, 26, true},
        {0x55, 27, true},
        {0x56, 28, true},
        {0x57, 29, true},
        {0x58, 29, true},
    };
    cd.loops = {
        {2, 497103u, 5071500u, Join::Copy, 0},
        {3, 567851u, 4718700u, Join::Copy, 0},
        {4, 633550u, 6218100u, Join::Copy, 0},
        {5, 500140u, 6085800u, Join::Copy, 0},
        {6, 798465u, 7541100u, Join::Copy, 0},
        {7, 553572u, 6041700u, Join::Copy, 0},
        {9, 608292u, 5336100u, Join::Copy, 0},
        {10, 669354u, 6791400u, Join::Copy, 0},
        {11, 466264u, 8555400u, Join::Copy, 0},
        {16, 729752u, 6350400u, Join::Copy, 0},
        {18, 538458u, 6615000u, Join::Copy, 0},
        {19, 522336u, 7585200u, Join::Copy, 0},
        {20, 459322u, 6350400u, Join::Copy, 0},
        {21, 568844u, 6438600u, Join::Copy, 0},
        {23, 436334u, 7320600u, Join::Copy, 0},
    };
    cd.volume = 133;
    return cd;
}

} // namespace neogecomp
