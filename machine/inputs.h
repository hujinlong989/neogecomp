// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The cabinet's controls as every board here is given them: a bit each, set while held.
#pragma once

#include <cstdint>

namespace neogecomp {

enum : uint32_t {
    kInUp = 1u << 0,
    kInDown = 1u << 1,
    kInLeft = 1u << 2,
    kInRight = 1u << 3,
    kInButton1 = 1u << 4,
    kInButton2 = 1u << 5,
    kInButton3 = 1u << 6,
    kInButton4 = 1u << 7,
};
// A second stick's way (the port's Twin stick, never the board's own: its reads take the low 8 bits): 0 not pushed, or 1
// to 8 clockwise from up. In the player's bits, so that replays, rewind, run-ahead and online play have it as the rest.
// (Bits 16 and up of player 1's are the trackball's in a game with one: such a game has no Twin stick)
inline constexpr unsigned kInAimShift = 20;
inline constexpr uint32_t kInAim = 0xFu << kInAimShift;
enum : uint32_t {
    kSysService = 1u << 0, // the service coin
    kSysTest = 1u << 1,    // the test button on the JAMMA edge
    kSysCoin1 = 1u << 2,
    kSysCoin2 = 1u << 3,
    kSysStart1 = 1u << 4,
    kSysStart2 = 1u << 5,
    kSysTestButton = 1u << 8, // the board's test button (the MVS's, by the JAMMA edge)
};

} // namespace neogecomp
