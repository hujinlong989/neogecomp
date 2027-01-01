// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Magical Drop II: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h). Worked
// out from the disc: the CD's 68000 program asks for tracks by number from many places, with no table by music
// command. Each command's song, recorded from the board, was matched with the disc's tracks by its notes, and with
// the program's own lists of tracks where it has them. A looped track plays to its end and starts again, as on the
// CD.
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline CdSoundtrack GameCdSoundtrack() {
    CdSoundtrack cd;
    cd.disc = "Magical Drop 2 (Japan) (En,Ja)";
    cd.tracks = {
        {2, 5732412u, 0x2c70f993u},
        {3, 3747912u, 0x1ec15cccu},
        {4, 3087588u, 0xb4ada29eu},
        {5, 8821764u, 0x72cc92b7u},
        {6, 8820588u, 0x58ebddc9u},
        {7, 8820588u, 0xe46b7aecu},
        {8, 8817648u, 0x17c0c64bu},
        {9, 8820588u, 0x525f0e31u},
        {10, 16580424u, 0xd2e812ddu},
        {11, 663264u, 0xaf32222au},
        {12, 663852u, 0x70504f4fu},
        {13, 706776u, 0x15af3a8bu},
        {14, 794976u, 0x5d1005b0u},
        {15, 4673424u, 0x6b463266u},
        {16, 9038736u, 0x1f76302au},
        {17, 16533384u, 0x8cc8fdbbu},
        {18, 8820588u, 0x6c136a24u},
        {19, 8818824u, 0xc803a79du},
        {20, 8820000u, 0xce9fc71au},
        {21, 8820000u, 0x4faa5584u},
        {22, 8820588u, 0x9aa817deu},
        {23, 8820588u, 0xeea89876u},
        {24, 839664u, 0x801d3774u},
        {25, 1942164u, 0x6d38bd4eu},
        {26, 1765764u, 0xd81269b9u},
    };
    cd.songs = {
        {0x01, 2, false},
        {0x02, 3, false},
        {0x03, 4, false},
        {0x04, 5, false},
        {0x05, 6, false},
        {0x06, 7, false},
        {0x07, 8, false},
        {0x08, 9, false},
        {0x09, 10, false},
        {0x0B, 11, true},
        {0x0C, 12, true},
        {0x0D, 13, true},
        {0x0E, 14, true},
        {0x0F, 15, false},
        {0x10, 16, false},
        {0x11, 17, false},
        {0x12, 18, false},
        {0x13, 19, false},
        {0x14, 20, false},
        {0x15, 21, false},
        {0x16, 22, false},
        {0x17, 23, false},
        {0x18, 24, true},
        {0x19, 25, false},
        {0x1A, 26, false},
    };
    cd.volume = 49;
    return cd;
}

} // namespace neogecomp
