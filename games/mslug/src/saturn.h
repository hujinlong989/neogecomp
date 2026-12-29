// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Metal Slug: its Sega Saturn version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h), whose music
// is the disc's audio tracks. Worked out from the disc: each of the board's songs, recorded on its own, was matched to
// its track by its notes. All have one but 2C (Game Over), which is left to the board. The tracks play their song a few
// times and fade out; a loop is two places before the fade, whole repeats of the song apart, where the music
// is most alike. The final scenes' tracks (12, 13) are not loops. The volume is the board's own songs' loudness against
// the disc's (the median of the 12).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    using Join = CdSoundtrack::Join;
    CdSoundtrack cd;
    cd.system = "Sega Saturn";
    cd.disc = "Metal Slug - Super Vehicle-001 (Japan)";
    cd.tracks = {
        {2, 5541900u, 0x77574107u},
        {3, 11384268u, 0x9a35e5d9u},
        {4, 12344472u, 0xa6fa6c48u},
        {5, 339276u, 0x14a1c2d2u},
        {6, 323400u, 0xf0db56edu},
        {7, 11380740u, 0x0e7e7a15u},
        {8, 11378976u, 0xc1eb279du},
        {9, 11378976u, 0xcb4ea746u},
        {10, 11374272u, 0x013988b8u},
        {11, 11379564u, 0x28c2e52bu},
        {12, 6440364u, 0x55d084deu},
        {13, 15265656u, 0xe0f45d99u},
    };
    cd.songs = {
        {0x20, 5, true},
        {0x21, 3, false},
        {0x22, 7, false},
        {0x23, 8, false},
        {0x24, 10, false},
        {0x25, 11, false},
        {0x26, 9, false},
        {0x27, 6, true},
        {0x28, 4, false},
        {0x29, 12, true},
        {0x2A, 13, false},
        {0x2B, 2, false},
    };
    cd.loops = {
        {2, 2046976u, 4737430u, Join::Copy, 0},
        {3, 1715008u, 6668798u, Join::Copy, 0},
        {4, 564328u, 9645516u, Join::Copy, 0},
        {7, 5571064u, 10862913u, Join::Copy, 0},
        {8, 2792800u, 8247646u, Join::Copy, 0},
        {9, 5439824u, 9347649u, Join::Copy, 0},
        {10, 2498584u, 10332758u, Join::Copy, 0},
        {11, 4500304u, 10988591u, Join::Copy, 0},
    };
    cd.volume = 92;
    cd.blend = 1.0f;
    return cd;
}

} // namespace neogecomp
