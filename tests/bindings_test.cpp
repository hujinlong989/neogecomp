// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The controls that can be bound (port/bindings.h): A + B and C + D, each pair on one key, called after the game's own
// names, unset until chosen, and the usual layout beside them. No game data. Built only when asked for
// (ninja bindings-test).
#include "../port/bindings.h"

#include <cstdio>
#include <cstring>

namespace {

int failed = 0;

void Expect(bool ok, const char *what) {
    printf("%s: %s\n", ok ? "ok" : "FAIL", what);
    failed += !ok;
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
    printf(failed ? "bindings-test: %d failed\n" : "bindings-test: passed\n", failed);
    return failed ? 1 : 0;
}
