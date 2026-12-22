// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Sengoku 2 (1993, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100090 (u32)       : the routine that runs the game now: 008680 while a stage is played, 008B58 to begin the next
//   0x100190 (u16)       : bit 15 = a game, not the demo
//   0x1001AE, 0x1001B0 (u16) : players 1's and 2's lives, this one too
//   0x1001B2, 0x1001B6 (u32) : ... and their scores, BCD
//   0x1001F6 (u16)       : the stage
//   0x102C6C, 0x102D6C   : the two players: +86 (u16) health, 6 when full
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

    constexpr uint32_t kRoutine = 0x100090, kPlayRoutine = 0x008680;
    constexpr uint32_t kGame = 0x100190, kLives = 0x1001AE, kScore = 0x1001B2, kStage = 0x1001F6;
    constexpr uint32_t kPlayers[2] = {0x102C6C, 0x102D6C}, kHealth = 0x86;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kHealthFull = 6;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 4; // (after them the ending, 4 and 5, the demo's, 6 and 7, and one more no game reaches)

    constexpr uint32_t kNextStagePc = 0x008B58; // a stage about to begin, the word at kStage its number

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && (Word(b, kGame) & 0x8000) != 0 &&
               (Byte(b, kBiosPlayers) != 0 || Byte(b, kBiosPlayers + 1) != 0);
    }
    int CurrentStage(const Board &b) {
        const int stage = Word(b, kStage);
        return InGame(b) && Long(b, kRoutine) == kPlayRoutine && stage < kStages ? stage : -1;
    }

    // The first stage of a new game: the one chosen (0 is only ever the first's number)
    bool NextStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Word(b, kStage) == 0) {
            SetWord(b, kStage, static_cast<uint16_t>(stage));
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
            if (CurrentStage(b) >= 0 && Byte(b, kBiosPlayers + side) == 1 && Word(b, kLives + side * 2) < 3) {
                SetWord(b, kLives + side * 2, 3);
            }
        }
    }

    // A coin, Start, and A through how to play and the story; score attack is player 1's from Start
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
        f.stages = {"First Area (157X)", "Second Area (194X)", "Third Area (199X)", "Fourth Area (Demon Castle)"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNextStagePc, "next stage", NextStage);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore)) : 0; };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x596E, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
