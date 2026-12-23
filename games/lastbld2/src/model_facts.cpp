// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Last Blade 2: its facts for the model viewer (runtime/lastblade_model.h). Read from the game's own program: the routine that
// begins an action (02B9DE), the one that steps it (02BD1A), and the task that does all the fighters do (032F44).
//
// (the characters' tables at 076134, what a list can do at 0762B4; a block has its action at 72, its list at 78 and how far
// into it it is at 7C).
#include "model_facts.h"

#include "../../../runtime/lastblade_model.h"

namespace neogecomp::lastbld2 {

namespace {
    // (the player select's: 1 once a side has its character, and once it has its style)
    constexpr uint32_t kChosen = 0x107CF0, kStyleChosen = 0x107CF4;

    lastblade::Places GamePlaces() {
        lastblade::Places p;
        p.blocks = 0x10E344;
        p.drawn = 0x10E3EC;
        p.pauseBits = 0x10EC01;
        p.paused = 0x10E43C;
        p.cameraX = 0x10E572;
        p.cameraY = 0x10E576;
        p.clockState = 0x10E596;
        p.boxTest = 0x10E474;
        p.notTesting = 0x036EA8;
        p.objects = 0x100600;
        p.end = 0x00176A;
        p.ended = 0x00160A;
        p.characters = 0x10E354;
        p.stage = 0x10E57C;
        p.actions = 0x076134;
        p.pictures = 0x200008;
        p.picturesOf = 0x00E5AC;
        p.made = 0x00E40C;
        p.another = 17;
        p.further = 0x1D4; // (02BB38)
        p.x = 0x80;
        p.height = 0x88;
        p.character = 0x60;
        p.facingRight = 0x41;
        p.side = 0x40;
        p.moved = 0x4A;
        p.turned = 0x46;
        p.frozen = 0xD1;
        p.push = 0xF2;
        p.outOfPlace = 0x154; // (032FC8)
        return p;
    }
} // namespace

const model::Description &Model() {
    static const model::Description d = [] {
        model::Description m = lastblade::Describe(GamePlaces(), [](const Board &b) {
            return fight::Byte(b, kChosen) && fight::Byte(b, kChosen + 1) && fight::Byte(b, kStyleChosen) && fight::Byte(b, kStyleChosen + 1);
        });
        // (17 is Kaede with the hair he has before his power wakes; 18, the straw doll, only ever has another's shape, and 19
        // is Shigen's number again)
        m.characters = {"Kaede", "Moriya", "Yuki", "Okina", "Akari", "Juzoh", "Washizuka", "Mukuro", "Amano", "Lee Rekka", "Zantetsu", "Shigen",
                        "Kagami", "Kojiroh", "Hibiki", "Setsuna", "Kouryu", "Kaede, black hair"};
        m.stages = {"Forest by the sea", "Battlefield", "Elephant parade", "Fields at sunset", "Graveyard under the moon", "Waterfall",
                    "Town at night", "Shrine in the rain", "Burnt land", "Burning house"};
        return m;
    }();
    return d;
}

} // namespace neogecomp::lastbld2
