// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// Twin stick (the Controls page, in the games whose hooks can aim apart from the way walked: runtime/runngun.h's
// Facts::twinStick): a gamepad's right stick as the way to shoot, in the player's bits as kInAim (machine/inputs.h).
#pragma once

#include "../machine/inputs.h"

#include <SDL3/SDL_gamepad.h>

#include <cstdint>

namespace port {

// How far the stick goes before it aims (of 32767, either way it is pushed: a circle, not a square)
inline constexpr int64_t kAimPushed = 14000;

// The nearest of the eight ways to a stick at x (right), y (down): kInAim's bits, or 0 near its middle
inline constexpr uint32_t AimBits(int64_t x, int64_t y) {
    if (x * x + y * y < kAimPushed * kAimPushed) {
        return 0;
    }
    const int64_t ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    // (an eighth of the circle each: straight within 22.5 degrees of an axis, whose tangent is 0.4142)
    const bool across = ay * 10000 < ax * 4142, along = ax * 10000 < ay * 4142;
    uint32_t way = 0;
    if (along) {
        way = y < 0 ? 1 : 5;
    } else if (across) {
        way = x > 0 ? 3 : 7;
    } else {
        way = x > 0 ? (y < 0 ? 2 : 4) : (y < 0 ? 8 : 6);
    }
    return way << neogecomp::kInAimShift;
}
inline uint32_t AimHeld(SDL_Gamepad *pad) {
    return pad ? AimBits(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX), SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY)) : 0;
}

// Online the controls are 16 bits a frame (port/netplay.h). An aim is sent as its way in bits 10 to 12 (the training
// tools', never sent) with Rapid shot and the first button both set: aiming shoots, so both held mean nothing more
inline constexpr uint32_t kAimSent = 1u << 15 | neogecomp::kInButton1, kAimSentShift = 10;
inline constexpr uint32_t PackAim(uint32_t bits) {
    const uint32_t way = (bits & neogecomp::kInAim) >> neogecomp::kInAimShift;
    bits &= ~(neogecomp::kInAim | 7u << kAimSentShift);
    if (way) {
        return bits | kAimSent | (way - 1) << kAimSentShift;
    }
    // (without an aim the two never go together: Shot held stays held either way, runtime/board_settings.cpp)
    return (bits & kAimSent) == kAimSent ? bits & ~(1u << 15) : bits;
}
inline constexpr uint32_t UnpackAim(uint32_t sent) {
    if ((sent & kAimSent) != kAimSent) {
        return sent;
    }
    const uint32_t way = ((sent >> kAimSentShift) & 7u) + 1;
    return (sent & ~(kAimSent | 7u << kAimSentShift)) | way << neogecomp::kInAimShift;
}

} // namespace port
