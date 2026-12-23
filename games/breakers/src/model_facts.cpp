// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Breakers: its facts for the model viewer (runtime/breakers_model.h). Read from the game's own program: the
// characters' set-ups (0215DC, begun at 01CEC0), the round loop (its fight at 01F9CC).
#include "model_facts.h"

#include "../../../runtime/breakers_model.h"

namespace neogecomp::breakers {

const model::Description &Model() {
    static const model::Description d = [] {
        breakers::Places p;
        p.player1 = 0x107140;
        p.chosen = 0x107062;
        p.phase = 0x107C18;
        p.fight = 0x01F9CC;
        p.objects = 0x107C98;
        p.stages = 0x1070E2;
        p.setUps = 0x0215DC;
        // (a table for the game's own display of a picture's number has all but the last: 01E6D4)
        p.firsts = {0x001, 0x1D1, 0x366, 0x4CC, 0x6D7, 0x8C0, 0xA79, 0xC5A, 0xE0E, 0xFB3};
        p.end = 0x08851A;
        model::Description m = breakers::Describe(p);
        m.characters = {"Sho", "Dao-Long", "Condor", "Tia", "Rila", "Alsion III", "Pielle", "Maherl", "Bai-Hu"};
        m.stages = {"Kabuki theatre", "Room of folding screens", "Railway station", "Temple in the marsh", "Great tree in the jungle",
                    "Pharaoh's tomb", "Restaurant", "Palace in the desert", "Hall at night"};
        return m;
    }();
    return d;
}

} // namespace neogecomp::breakers
