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

// A hack whose select screen has the secret characters always: its game's hooks for them stay on, with no switch
#ifdef NEOGECOMP_ALWAYS_SECRET
constexpr bool kAlwaysSecret = true;
#else
constexpr bool kAlwaysSecret = false;
#endif

// model::Description::press in a hack whose select screen is slower to read the controls than its game's
#ifdef NEOGECOMP_PRESS_FRAMES
constexpr int PressFrames(int) {
    return NEOGECOMP_PRESS_FRAMES;
}
#else
constexpr int PressFrames(int frames) {
    return frames;
}
#endif

// Where a bank of the program is in the ROM, in a hack whose banks are so many bytes sooner than its game's
#ifdef NEOGECOMP_BANKS_SOONER
constexpr uint32_t BankAt(uint32_t place) {
    return place - NEOGECOMP_BANKS_SOONER;
}
#else
constexpr uint32_t BankAt(uint32_t place) {
    return place;
}
#endif

// model::Description::walk in a hack whose cursor stays on a fighter once picked
#ifdef NEOGECOMP_WALK_SELECT
constexpr bool kWalkSelect = true;
#else
constexpr bool kWalkSelect = false;
#endif

// Facts::selectAfterJoin in a hack that comes to its select screen sooner or later than its game does
#ifdef NEOGECOMP_SELECT_AFTER_JOIN
constexpr int SelectAfterJoin(int) {
    return NEOGECOMP_SELECT_AFTER_JOIN;
}
#else
constexpr int SelectAfterJoin(int frames) {
    return frames;
}
#endif

} // namespace neogecomp
