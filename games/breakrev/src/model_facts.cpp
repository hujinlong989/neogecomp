// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Breakers Revenge: its facts for the model viewer (runtime/breakers_model.h). Read from the game's own program: the
// characters' set-ups (023AFA, begun at 01F014), the round loop (its fight at 021E40).
#include "model_facts.h"

#include "../../../runtime/breakers_model.h"

namespace neogecomp::breakrev {

const model::Description &Model() {
    static const model::Description d = [] {
        breakers::Places p;
        p.player1 = 0x10715C;
        p.chosen = 0x107066;
        p.phase = 0x107C34;
        p.fight = 0x021E40;
        p.objects = 0x107CD6;
        p.stages = 0x1070F0;
        p.setUps = 0x023AFA;
        // (a table for the game's own display of a picture's number has all but the last two: 020B48)
        p.firsts = {0x001, 0x1D1, 0x366, 0x4CC, 0x6D7, 0x8C0, 0xA79, 0xC5A, 0xE0E, 0xFB3, 0x1185};
        p.end = 0x0904EE;
        model::Description m = breakers::Describe(p);
        m.characters = {"Sho", "Dao-Long", "Condor", "Tia", "Rila", "Alsion III", "Pielle", "Maherl", "Bai-Hu", "Saizo"};
        m.stages = {"Kabuki theatre", "Room of folding screens", "Railway station", "Temple in the marsh", "Jungle at night", "Pharaoh's tomb",
                    "Restaurant", "Palace in the desert", "Hall at night", "Castle roof by moonlight"};
        return m;
    }();
    return d;
}

} // namespace neogecomp::breakrev
