// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The touch screen's controls (port/touch.h) on a phone held sideways: one button, two side by side with one thumb (A+B,
// C+D), the stick's ways, Coin and Start never pressed with another. No game data. Built only when asked for
// (ninja touch-test).
#include "../port/bindings.h"
#include "../port/touch.h"

#include <cstdio>

namespace {

int failed = 0;

void Expect(uint32_t got, uint32_t want, const char *what) {
    printf("%s: %s (%03X)\n", got == want ? "ok" : "FAIL", what, got);
    failed += got != want;
}

} // namespace

int main() {
    const float w = 2400, h = 1080, pw = h * 4 / 3, side = (w - pw) / 2;
    // (as TouchControls::Layout places them)
    const float button = std::min(side * 0.16f, h * 0.09f), half = button * 2.35f / 2, bx = w - side / 2, by = h * 0.62f;
    const uint32_t a = 1u << port::kFirstButton, b = a << 1, c = a << 2, d = a << 3;
    auto press = [&](float x, float y) {
        port::TouchControls touch("A|B|C|D");
        touch.Layout(static_cast<int>(w), static_cast<int>(h), SDL_FRect{side, 0, pw, h});
        touch.Scripted(SDL_EVENT_FINGER_DOWN, x, y);
        return touch.Read(false);
    };
    Expect(press(bx - half, by + half), a, "A, below at the left");
    Expect(press(bx + half, by + half), b, "B, below at the right");
    Expect(press(bx - half, by - half), c, "C, above at the left");
    Expect(press(bx + half, by - half), d, "D, above at the right");
    Expect(press(bx, by + half), a | b, "between A and B: both");
    Expect(press(bx, by - half), c | d, "between C and D: both");
    Expect(press(bx, by), 0, "the middle of the four: none");
    const float sx = side / 2, sy = h * 0.66f, reach = std::min(side * 0.4f, h * 0.2f);
    Expect(press(sx + reach, sy), 0x08, "the stick right");
    Expect(press(sx + reach * 0.7f, sy + reach * 0.7f), 0x0A, "the stick down and right");
    // A finger slid from the stick's down to right, as a quarter circle, and from A onto A+B
    port::TouchControls touch("A|B|C|D");
    touch.Layout(static_cast<int>(w), static_cast<int>(h), SDL_FRect{side, 0, pw, h});
    touch.Scripted(SDL_EVENT_FINGER_DOWN, sx, sy + reach);
    Expect(touch.Read(false), 0x02, "a quarter circle: down");
    touch.Scripted(SDL_EVENT_FINGER_MOTION, sx + reach * 0.7f, sy + reach * 0.7f);
    Expect(touch.Read(false), 0x0A, "... down and right");
    touch.Scripted(SDL_EVENT_FINGER_MOTION, sx + reach, sy);
    Expect(touch.Read(false), 0x08, "... right");
    port::TouchControls slid("A|B|C|D");
    slid.Layout(static_cast<int>(w), static_cast<int>(h), SDL_FRect{side, 0, pw, h});
    slid.Scripted(SDL_EVENT_FINGER_DOWN, bx - half, by + half);
    slid.Read(false);
    slid.Scripted(SDL_EVENT_FINGER_MOTION, bx, by + half);
    Expect(slid.Read(false), a | b, "A slid to between A and B: both");
    printf(failed ? "touch-test: %d failed\n" : "touch-test: passed\n", failed);
    return failed ? 1 : 0;
}
