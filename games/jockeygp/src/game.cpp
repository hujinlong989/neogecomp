// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Jockey Grand Prix: where it keeps what the tools need. A horse-racing medal game for one or two players at once: bets on the
// winner or the first two, a clock to place them by, then the race. Its cartridge has battery-backed RAM and a port the medal
// hoppers answer on.
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

using sports::Byte;
using sports::Word;

namespace {
    constexpr uint32_t kCredits[2] = {0x2000C2, 0x2000C6}; // long words in the cartridge's RAM
    constexpr uint8_t kFewest = 50;                        // (what the credits are kept up to)
    constexpr uint32_t kClock = 0x105A9E;                  // the seconds left to bet, a word
    constexpr uint16_t kFullClock = 28;
    constexpr uint32_t kMotors = 0x1011F6;                 // bits 0 and 1: player 1's and player 2's hopper turning
    constexpr int kMedalFrames = 4;                        // (half the time a medal takes to pass the hopper's switch)

    // (the cartridge's RAM: machine/neogeo.h)
    size_t At(uint32_t address) {
        return 0x10000 + (address & (Board::kBrezzaRam - 1));
    }
    uint32_t Credits(const Board &b, int player) {
        uint32_t v = 0;
        for (uint32_t i = 0; i < 4; i++) {
            v = v << 8 | b.backup[At(kCredits[player] + i)];
        }
        return v;
    }

    bool Running(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && b.backup.size() >= 0x10000 + Board::kBrezzaRam;
    }
    bool Playing(Board &b) {
        return Running(b) && (Credits(b, 0) != 0 || Credits(b, 1) != 0);
    }

    // The hoppers: full, a medal past the switch (its bit low) every few frames for as long as the game turns the motor
    uint16_t Port(Board &b, int which) {
        if (which != 0) {
            return 0;
        }
        const bool passing = (b.frame / kMedalFrames) % 2 != 0;
        return static_cast<uint16_t>(~(passing ? Byte(b, kMotors) & 3u : 0u));
    }

    // Start puts coins in for a player with no credits left (with credits it closes the betting, the game's own use of it)
    void FreePlay(Board &b) {
        if (!Running(b)) {
            return;
        }
        const bool coin = b.frame % 16 < 6;
        for (int p = 0; p < 2; p++) {
            if (coin && Credits(b, p) == 0 && (b.system & (p == 0 ? Board::kStart1 : Board::kStart2)) != 0) {
                b.systemHeld |= p == 0 ? Board::kCoin1 : Board::kCoin2;
            }
        }
    }

    void InfiniteCredits(Board &b) {
        if (!Playing(b)) {
            return;
        }
        for (int p = 0; p < 2; p++) {
            // (a player cashing out is paid what they have, to the last medal)
            const uint32_t have = Credits(b, p);
            if (have != 0 && have < kFewest && (Byte(b, kMotors) & (1u << p)) == 0) {
                b.backup[At(kCredits[p] + 3)] = kFewest;
            }
        }
    }
    void HoldClock(Board &b) {
        if (Playing(b) && Word(b, kClock) > 0 && Word(b, kClock) < kFullClock) {
            sports::SetWord(b, kClock, kFullClock);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.playing = Playing;
        f.freePlay = FreePlay;
        f.freePlayHelp = "Start puts a coin in for a player who has no credits: no coin button needed.";
        f.aids = {{"infinite_credits", "Infinite credits", "There are always credits to bet.", InfiniteCredits},
                  {"no_hurry", "Take your time", "The clock for placing bets stands still.", HoldClock}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.wire = [](Board &b) { b.cartPort = Port; };
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0xC4, 0xD8, 0x07, 0};
        g.soundtrack.effects = 1u << (0xD2 - 0xC4) | 1u << (0xD7 - 0xC4); // (the attendant's bell, the gallop)
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
