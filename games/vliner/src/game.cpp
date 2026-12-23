// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// V-Liner: where it keeps what the tools need. A fruit machine: five reels and five lines, a bonus game and a double-up. Its
// cartridge has battery-backed RAM and its own ports, where the coin slots and the operator's key are.
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

namespace {
    constexpr uint32_t kCredits = 0x2000B8;      // eight decimal digits
    constexpr uint8_t kFewest = 0x50;           // (what the credits are kept up to: enough for the highest bet)
    constexpr uint16_t kCoinA = 1, kCoinB = 2, kOperator = 0x10;

    // (the cartridge's RAM: machine/neogeo.h)
    size_t At(uint32_t address) {
        return 0x10000 + (address & (Board::kBrezzaRam - 1));
    }
    uint32_t Credits(const Board &b) {
        uint32_t v = 0;
        for (uint32_t i = 0; i < 4; i++) {
            v = v << 8 | b.backup[At(kCredits + i)];
        }
        return v;
    }

    bool Running(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && b.backup.size() >= 0x10000 + Board::kBrezzaRam;
    }
    bool Playing(Board &b) {
        return Running(b) && Credits(b) != 0;
    }

    uint16_t Port(Board &b, int which) {
        if (which != 0) {
            return 0; // (what the cabinet is set up as: the first of its tables)
        }
        const uint32_t held = b.system | b.systemHeld;
        uint16_t on = 0;
        on |= (held & Board::kCoin1) != 0 ? kCoinA : 0;
        on |= (held & Board::kCoin2) != 0 ? kCoinB : 0;
        on |= (held & Board::kTest) != 0 ? kOperator : 0;
        return static_cast<uint16_t>(~on);
    }

    // Start puts coins in, as long as it is held (the game has no use for it: its own Start is a button)
    void FreePlay(Board &b) {
        if (Running(b) && (b.system & Board::kStart1) != 0 && b.frame % 16 < 4) {
            b.systemHeld |= Board::kCoin1;
        }
    }

    void InfiniteCredits(Board &b) {
        if (Running(b) && Credits(b) < kFewest) {
            b.backup[At(kCredits + 3)] = kFewest;
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.playing = Playing;
        f.freePlay = FreePlay;
        f.freePlayHelp = "Start puts coins in, for as long as it is held: no coin button needed.";
        f.aids = {{"infinite_credits", "Infinite credits", "There are always credits to bet.", InfiniteCredits}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.wire = [](Board &b) {
            b.cartPort = Port;
            b.cartCoins = true;
        };
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x3038, 0x20, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x16 | 1u << 0x17 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D | 1u << 0x1E;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
