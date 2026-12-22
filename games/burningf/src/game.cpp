// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Burning Fight (1991, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x10000D (u8)        : what the game does now (the table of its routines is at 0011DC): 0 begins a scene, 1 plays it
//   0x100022 (u8)        : not 0 = the demo
//   0x100090 (u16)       : the scene; a stage is one or more of them (0014E8, 001542 and 001582 read its song, its
//                          pictures and its time)
//   0x100200, 0x100280   : the two players: +20 (u16) health, 00FF when full; +30 (u8) lives, this one too
//   0x10C004 (u32)       : player 1's score, BCD, in tenths of a point
//   0x10D002 (u16)       : the clock: seconds in BCD, then 96 to 0 of one
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kMode = 0x10000D, kDemo = 0x100022, kScene = 0x100090, kScore = 0x10C004, kClock = 0x10D002;
    constexpr uint32_t kPlayers[2] = {0x100200, 0x100280}, kHealth = 0x20, kLives = 0x30;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kHealthFull = 0xFF;
    constexpr uint8_t kPlays = 1, kClockFull = 0x60;
    constexpr uint64_t kBooted = 300;
    // The scene each stage begins at, and the one after the last
    constexpr uint16_t kFirstScene[] = {0, 1, 3, 5, 6, 12};
    constexpr int kStages = 5;

    constexpr uint32_t kBeginScenePc = 0x0011FC; // the routine that begins the scene whose number is at kScene

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && Byte(b, kDemo) == 0 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint16_t scene = Word(b, kScene);
        if (InGame(b) && Byte(b, kMode) == kPlays) {
            for (int i = 0; i < kStages; i++) {
                if (scene >= kFirstScene[i] && scene < kFirstScene[i + 1]) {
                    return i;
                }
            }
        }
        return -1;
    }

    // The first scene of a new game: the chosen stage's (0 is only ever the first's number)
    bool BeginScene(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Word(b, kScene) == 0) {
            SetWord(b, kScene, kFirstScene[stage]);
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t player : kPlayers) {
            const uint16_t health = Word(b, player + kHealth);
            if (CurrentStage(b) >= 0 && health > 0 && health < kHealthFull) {
                SetWord(b, player + kHealth, kHealthFull);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (CurrentStage(b) >= 0 && Byte(b, kPlayers[side] + kLives) > 0 && Byte(b, kPlayers[side] + kLives) < 2) {
                beat::SetByte(b, kPlayers[side] + kLives, 2);
            }
        }
    }

    void InfiniteTime(Board &b) {
        if (CurrentStage(b) >= 0 && Byte(b, kClock) > 0 && Byte(b, kClock) < kClockFull) {
            beat::SetByte(b, kClock, kClockFull);
        }
    }

    // A coin, Start, and A through How to play and the player select; score attack is player 1's from Start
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
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginScenePc, "begin scene", BeginScene);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore)) / 10 : 0; };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4B07, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
