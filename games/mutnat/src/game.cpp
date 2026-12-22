// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Mutation Nation (1992, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x101000 (u16)       : what the game does now (an offset into the table of routines at 0028EC): 10 begins a scene,
//                          14 plays it
//   0x101060 (u16)       : the scene. Areas are several scenes each; the memory card's table of the ones they begin at is
//                          at 0021B2. 13 is How to play, 21 the opening
//   0x101562 (u8)        : a boss's clock: seconds from 99, 0 without one
//   0x1000C2 (u32)       : player 1's score, BCD
//   0x102000, 0x102100   : the two players: +18 (u16) health, 40 when full. There are no lives: a player falls and continues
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

    constexpr uint32_t kMode = 0x101000, kScene = 0x101060, kScore = 0x1000C2, kClock = 0x101562;
    constexpr uint32_t kPlayers[2] = {0x102000, 0x102100}, kHealth = 0x18;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kHealthFull = 0x40, kPlays = 0x14;
    constexpr uint8_t kClockFull = 99;
    constexpr uint64_t kBooted = 300;
    // The scene each area begins at, and the one after the last
    constexpr uint16_t kAreas[] = {0x00, 0x04, 0x08, 0x0C, 0x10, 0x14, 0x1D};
    constexpr int kStages = 6;

    constexpr uint32_t kBeginScenePc = 0x0041EE; // the routine that begins the scene whose number is at kScene

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint16_t scene = Word(b, kScene);
        if (InGame(b) && Word(b, kMode) == kPlays && scene != 0x13) {
            for (int i = 0; i < kStages; i++) {
                if (scene >= kAreas[i] && scene < kAreas[i + 1]) {
                    return i;
                }
            }
        }
        return -1;
    }

    // The first scene of a new game: the chosen area's (0 is only ever the first's number)
    bool BeginScene(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Word(b, kScene) == 0) {
            SetWord(b, kScene, kAreas[stage]);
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

    void InfiniteTime(Board &b) {
        if (CurrentStage(b) >= 0 && Byte(b, kClock) > 0 && Byte(b, kClock) < kClockFull) {
            beat::SetByte(b, kClock, kClockFull);
        }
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
        f.stages = {"Area 1", "Area 2", "Area 3", "Area 4", "Area 5", "Area 6"};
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
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore)) : 0; };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xD697, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
