// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Baseball Stars 2: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).
// Worked out from the disc: the CD's sound program keeps the cartridge's table of command types, with a type of its
// own for a command that plays a track, and two bytes a command after it: how (looped or once) and the track. The CD
// plays a looped track to its end and starts it again. 5 go back to an earlier part before the end, to the sample,
// and loop there (`loops`); the others start again, as on the CD. One song the cartridge repeats is played once on
// the CD, long enough for a fight or a screen; here it repeats. Commands 30, 31, 40, 41, 42, 43, 44, 45: no track,
// the board's.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.disc = "Baseball Stars 2 (Japan) (En,Ja)";
    cd.tracks = {
        {2, 1031940u, 0x462fd9b7u},
        {3, 3622080u, 0x8ed6dec0u},
        {4, 897876u, 0x492adec4u},
        {5, 1896888u, 0xa5e284fau},
        {6, 1812804u, 0x83ad2cb7u},
        {7, 617988u, 0xaadb8c59u},
        {8, 723828u, 0x5e2b3411u},
        {9, 14773500u, 0x60a60831u},
        {10, 13775664u, 0x3902419eu},
        {11, 14157276u, 0x8bcc033au},
        {12, 13935012u, 0xca233f89u},
        {13, 853188u, 0x5f26f95fu},
        {14, 1825152u, 0x3b79c47eu},
        {15, 2623656u, 0x4f5c14d4u},
    };
    cd.songs = {
        {0x21, 10, false},
        {0x22, 3, false},
        {0x23, 12, false},
        {0x24, 5, true},
        {0x25, 9, false},
        {0x26, 11, false},
        {0x27, 7, true},
        {0x28, 15, false},
        {0x29, 2, true},
        {0x2A, 14, true},
        {0x2B, 13, true},
        {0x2C, 4, true},
        {0x2D, 6, true},
        {0x2E, 8, true},
    };
    cd.loops = {
        {3, 1277275u, 2690100u, Join::Copy, 0},
        {9, 549611u, 10098900u, Join::Copy, 0},
        {10, 571929u, 7232400u, Join::Copy, 0},
        {11, 660540u, 9790200u, Join::Copy, 0},
        {12, 531272u, 7849800u, Join::Copy, 0},
    };
    cd.volume = 108;
    return cd;
}

} // namespace neogecomp
