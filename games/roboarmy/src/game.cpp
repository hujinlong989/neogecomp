// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Robo Army (1991, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x104006 (u16)       : what the game does now (the table of its routines is at 0009E0): 4 begins a stage, 5 plays it
//   0x104028 (u16)       : the stage, which 0073CC works out from the byte at 10E056: the part played now, two a stage
//   0x104044 (3 bytes)   : player 1's score, BCD
//   0x1062D8 (u16)       : how far the stage has scrolled
//   0x1000D2, 0x1001D2 (u8) : players 1's and 2's lives left; the byte after it health, 10 when full
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kMode = 0x104006, kStage = 0x104028, kPart = 0x10E056, kScore = 0x104044, kScroll = 0x1062D8;
    constexpr uint32_t kPlayers[2] = {0x1000D2, 0x1001D2}, kHealth = 1;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint8_t kHealthFull = 10;
    constexpr uint16_t kPlays = 5;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 7; // (after them the ending)

    constexpr uint32_t kBeginStagePc = 0x0073A2; // the routine that begins the stage kPart is in

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && // (2: a game, 1: the demo)
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const int stage = Word(b, kStage);
        return InGame(b) && Word(b, kMode) == kPlays && stage < kStages ? stage : -1;
    }

    // The first stage of a new game: the one chosen (0 is only ever the first part's number)
    bool BeginStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Byte(b, kPart) == 0) {
            beat::SetByte(b, kPart, static_cast<uint8_t>(stage < 6 ? stage * 2 : 11));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t player : kPlayers) {
            const uint8_t health = Byte(b, player + kHealth);
            if (CurrentStage(b) >= 0 && health > 0 && health < kHealthFull) {
                beat::SetByte(b, player + kHealth, kHealthFull);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (CurrentStage(b) >= 0 && Byte(b, kBiosPlayers + side) == 1 && Byte(b, kPlayers[side]) < 2) {
                beat::SetByte(b, kPlayers[side], 2);
            }
        }
    }

    // Widescreen: the stage is sprites 1-32, a plane 512 pixels round. The first 512 are there from the beginning; from
    // then on the next column is written 350 pixels from the board's left edge, so the view goes no farther right than
    // that, and no farther left than the stage's own beginning
    bool Scenery(Board &b) {
        // (the bosses' rooms, the odd parts but the last, and the two ways down on a rope are drawn for one screen only)
        const uint8_t part = Byte(b, kPart);
        if (part == 4 || part == 10 || (part < 10 && part % 2)) {
            return false;
        }
        b.video.fixEdges = true; // (the black bar behind the scores)
        b.video.viewLeft = -std::min<int>(Word(b, kScroll), NeoVideo::kWideWidth - 350);
        return true;
    }

    // A coin, Start, and A through How to play; score attack is player 1's from Start
    int UnseenTo(Board &b, int stage) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : CurrentStage(b) >= 0)) {
            return -1;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        if (!InGame(b)) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t % 20 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    beat::Facts Facts() {
        beat::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginStagePc, "begin stage", BeginStage);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore) >> 8) : 0; };
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5313, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
