// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// A game's facts used by a hack of it too (docs/ADDING_A_GAME.md, 1a). The hack's src/game.cpp takes in the game's own, and
// where the hack's program has a place elsewhere, the game's sources name it as At(0x...) and the hack's src/places.h lists
// where each is there. tools/m68k/recomp.py reads the same list for the hooks (--places).
#pragma once
#include <cstdint>

namespace neogecomp {

#ifdef NEOGECOMP_PLACES
consteval uint32_t At(uint32_t place) {
    for (const auto &p : kPlaces) {
        if (p[0] == place) {
            return p[1];
        }
    }
    throw "a place the hack's places.h does not list"; // (in a constant: the build stops)
}
#else
consteval uint32_t At(uint32_t place) {
    return place;
}
#endif

} // namespace neogecomp
