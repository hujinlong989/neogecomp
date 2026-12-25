// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The controls that can be bound (port/bindings.h): A + B and C + D, each pair on one key, called after the game's own
// names, unset until chosen, and the usual layout beside them. No game data. Built only when asked for
// (ninja bindings-test).
#include "../port/bindings.h"
#include "../port/twin_stick.h"

#include <cstdio>
#include <cstring>

namespace {

int failed = 0;

void Expect(bool ok, const char *what) {
    printf("%s: %s\n", ok ? "ok" : "FAIL", what);
    failed += !ok;
}
// (one of thousands: said only when wrong)
void Every(bool ok, const char *what) {
    if (!ok) {
        Expect(false, what);
    }
}

} // namespace

int main() {
    const port::BoundTable &t = port::MakeBoundTable(2, "A|B|C|D");
    recomp::Bindings b = recomp::DefaultBindings(t.table);
    const int ab = recomp::ActionNamed(t.table, "ab"), cd = recomp::ActionNamed(t.table, "cd");
    Expect(t.table.count <= recomp::kBindMaxActions, "the table fits");
    Expect(ab == port::kFirstPair && cd == ab + 1, "the pairs are where kFirstPair says");
    if (failed) {
        return 1;
    }
    Expect(!strcmp(t.actions[ab].title, "A + B") && !strcmp(t.actions[cd].title, "C + D"), "called A + B and C + D");
    const port::BoundTable &named = port::MakeBoundTable(2, "Punch|Kick|Throw|Strong");
    Expect(!strcmp(named.actions[ab].title, "Punch + Kick") && !strcmp(named.actions[cd].title, "Throw + Strong"), "a game's own names");
    for (int p = 0; p < 2; p++) {
        for (int action : {ab, cd}) {
            Expect(b.key[p][action] == SDL_SCANCODE_UNKNOWN && b.pad[p][action] == recomp::PadInput{}, "unset until chosen");
        }
    }
    bool keys[SDL_SCANCODE_COUNT] = {};
    const auto held = [&](int player, SDL_Scancode key) {
        keys[key] = true;
        const uint32_t bits = port::BoundBits(t, b, player, keys, nullptr);
        keys[key] = false;
        return bits;
    };
    recomp::ApplyBinding(b, t.table, "keyboard1", "ab", "Q");
    recomp::ApplyBinding(b, t.table, "keyboard2", "cd", "W");
    Expect(held(0, SDL_SCANCODE_Q) == 0x30, "player 1's A + B");
    Expect(held(1, SDL_SCANCODE_W) == 0xC0, "player 2's C + D");
    Expect(held(0, SDL_SCANCODE_W) == 0 && held(1, SDL_SCANCODE_Q) == 0, "each player's own");
    Expect(held(0, SDL_SCANCODE_Z) == 0x10 && held(0, SDL_SCANCODE_V) == 0x80, "A and D alone as before");
    Expect(held(0, SDL_SCANCODE_S) == port::kRapidBit && held(0, SDL_SCANCODE_R) == port::kRewindBit, "Rapid shot and Rewind as before");
    Expect(b.pad[0][recomp::ActionNamed(t.table, "fast_forward")].axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, "fast forward's trigger as before");
    // Twin stick (port/twin_stick.h): the right stick's eight ways, and an aim as it is sent online
    const int ways[8][2] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
    for (uint32_t i = 0; i < 8; i++) {
        const uint32_t aim = (i + 1) << neogecomp::kInAimShift;
        Every(port::AimBits(ways[i][0] * 32767, ways[i][1] * 32767) == aim, "a way of the stick, clockwise from up");
        Every(port::AimBits(ways[i][0] * 7000, ways[i][1] * 7000) == 0, "none near the stick's middle");
        for (uint32_t bits = 0; bits < 0x400; bits++) {
            const uint32_t sent = port::PackAim(bits | aim), back = port::UnpackAim(sent);
            Every(sent <= 0xFFFF && !(sent & 0x6000), "sent in 16 bits, the rematch's and the pause's not touched");
            Every((back | neogecomp::kInButton1) == (bits | aim | neogecomp::kInButton1), "an aim comes back as it was");
        }
    }
    Every(port::AimBits(-32768, -32768) == 8u << neogecomp::kInAimShift, "the stick's very corner");
    Every(port::AimBits(30000, -9000) == 3u << neogecomp::kInAimShift, "a little off straight is straight");
    for (uint32_t bits = 0; bits < 0x400; bits++) {
        Every(port::UnpackAim(port::PackAim(bits)) == bits, "no aim: as held");
        const uint32_t rapid = port::UnpackAim(port::PackAim(bits | port::kRapidBit));
        Every(rapid == ((bits & 0x10) ? bits : bits | port::kRapidBit), "Rapid shot with no aim makes none");
    }
    // ... and read from a gamepad (one of SDL's own making)
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    if (SDL_Init(SDL_INIT_GAMEPAD)) {
        const SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
        SDL_Gamepad *pad = id ? SDL_OpenGamepad(id) : nullptr;
        Expect(pad != nullptr, "a gamepad made");
        if (pad) {
            SDL_SetJoystickVirtualAxis(SDL_GetGamepadJoystick(pad), SDL_GAMEPAD_AXIS_RIGHTX, 32767);
            SDL_SetJoystickVirtualAxis(SDL_GetGamepadJoystick(pad), SDL_GAMEPAD_AXIS_RIGHTY, -32768);
            SDL_SetJoystickVirtualAxis(SDL_GetGamepadJoystick(pad), SDL_GAMEPAD_AXIS_LEFTX, -32768);
            SDL_UpdateGamepads();
            Expect(port::AimHeld(pad) == 2u << neogecomp::kInAimShift, "the right stick up and right aims there");
            Expect(port::BoundBits(t, b, 0, keys, pad) == 0x04, "while the left stick goes left, and no more is held");
            SDL_CloseGamepad(pad);
        }
        SDL_Quit();
    }
    printf(failed ? "bindings-test: %d failed\n" : "bindings-test: passed\n", failed);
    return failed ? 1 : 0;
}
