// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Puzzle Bobble (1994, Taito): its facts for the 1v1 games' toolkit (runtime/sports.h). Played alone it is 30 rounds, one
// after the other (Start at round); of two players it is a match, with match replays, taking over a side and online sets.
// The board has no computer player.
//
// Work RAM notes (base a5 = 0x108000; found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x10226C (u16) : who plays: 1 = 1P alone, 2 = 2P alone, 3 = a match of the two (006D10)
//   0x10226E (u16) : the round's result: 0 while it is played; a match's round is 1 = 1P's, 2 = 2P's, 3 = both (005ED8)
//   0x102270 (u16) : the round, from 0; the 30th's clearing is the game's end (0058FE). 0x102272 : how many were played.
//                    The program still has its makers' own way to choose it (006E64), which sets these two
//   0x102278, 7A   : rounds 1P / 2P won in the match
//   0x1021C8 (u16) : flags: bit 12 = the round is over, bit 13 = the match (or the game) is
//   0x105A6E, 0x106D4E : each side's bubbles: +0x32 (u16) shots until the ceiling comes down (counted at 01BD72; 0 = none
//                    has been set), +0x40 (u16) the ceiling's place
//   0x108202, 0x10829E : each side's launcher: +0x08 (u32) its score, +0x18 (u16) what it is at (0 = aiming, 7 = lost),
//                    +0x1A (u16) frames of that left: aiming, until it shoots by itself (600)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kPlayers = 0x10226C;
    constexpr uint32_t kResult = 0x10226E;
    constexpr uint32_t kRound = 0x102270, kRoundsPlayed = 0x102272;
    constexpr uint32_t kWins = 0x102278;
    constexpr uint32_t kFlags = 0x1021C8;
    constexpr uint16_t kRoundOver = 0x1000;
    constexpr uint32_t kBubbles[] = {0x105A6E, 0x106D4E};
    constexpr uint32_t kLauncher[] = {0x108202, 0x10829E};
    constexpr uint16_t kShotTime = 0x258;
    constexpr int kRounds = 30;

    // A new game's first round is about to be set up: who plays is known, the round is still the first (after 006E3C)
    constexpr uint32_t kNewGamePc = 0x00423A;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, 0x10FDB6) == 1 || Byte(b, 0x10FDB7) == 1);
    }

    bool InMatch(const Board &b) {
        return Started(b) && Word(b, kPlayers) == 3;
    }

    // (alone or against each other)
    bool Playing(Board &b) {
        return Started(b) && Word(b, kPlayers) != 0 && Word(b, kResult) == 0 && (Word(b, kFlags) & kRoundOver) == 0;
    }

    bool MatchPlaying(Board &b) {
        return InMatch(b) && Playing(b);
    }

    int Wins(const Board &b, uint32_t side) {
        return Word(b, kWins + side * 2);
    }

    // (the rounds won; the last one's is counted a while after it is over, so by its result till then)
    void Lives(const Board &b, int out[2]) {
        const uint16_t result = Word(b, kResult);
        for (uint32_t side = 0; side < 2; side++) {
            out[side] = Wins(b, side) * 2 + ((result >> side) & 1);
        }
    }

    int Round(const Board &b) {
        return InMatch(b) ? 1 + Wins(b, 0) + Wins(b, 1) : 0;
    }

    int Match(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }

    int CurrentRound(const Board &b) {
        return Started(b) && (Word(b, kPlayers) == 1 || Word(b, kPlayers) == 2) ? Word(b, kRound) : -1;
    }

    // Start at round: as the makers' own chooser sets it
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kRounds && Word(b, kPlayers) != 3 && Word(b, kRound) == 0) {
            SetWord(b, kRound, static_cast<uint16_t>(want));
            SetWord(b, kRoundsPlayed, static_cast<uint16_t>(want));
        }
        return false;
    }

    // Take your time: the launcher never shoots by itself
    void NoHurry(Board &b) {
        for (const uint32_t launcher : kLauncher) {
            const uint16_t left = Word(b, launcher + 0x1A);
            if (Playing(b) && Word(b, launcher + 0x18) == 0 && left > 0 && left < kShotTime) {
                SetWord(b, launcher + 0x1A, kShotTime);
            }
        }
    }

    // Ceiling stays: a shot never is the one that brings it down (nor the one before, which shakes the bubbles)
    void CeilingStays(Board &b) {
        for (const uint32_t bubbles : kBubbles) {
            const uint16_t left = Word(b, bubbles + 0x32);
            if (Playing(b) && left > 0 && left < 4) {
                SetWord(b, bubbles + 0x32, 4);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kRounds; i++) {
            f.stages.push_back("Round " + std::to_string(i));
        }
        f.stageLabel = "Start at round";
        f.stageHelp = "A new game played alone starts at the round chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewGamePc, "new game", NewGame);
            }
        };
        f.stage = CurrentRound;
        f.aids = {{"no_hurry", "Take your time", "The launcher never shoots by itself, however long you aim.", NoHurry},
                  {"ceiling_stays", "Ceiling stays", "The ceiling never comes down, however many shots you take.", CeilingStays}};
        f.playing = MatchPlaying;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4C80, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
