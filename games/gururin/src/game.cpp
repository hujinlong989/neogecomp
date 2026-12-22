// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Gururin (1994, Face): its facts for the 1v1 games' toolkit (runtime/sports.h). Three games in one: the levels, alone;
// eight opponents, one after the other; two players, the best of three rounds. So Start at has the opponents and the levels,
// and the games with two boards have match replays and taking over a side.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100E0B (u8)  : what is played: bit 7 = a game (not the demo), bit 6 = two boards, bit 5 = against the computer. Bits 0
//                    and 1 the game never uses: here, player 1's / 2's side was given to a person
//   0x101142 (u16) : the opponent, from 0; after the eighth the game is won (000CA2)
//   0x101118 (u16) : 1 = the person against the computer is player 2
//   0x101120 (u16) : nonzero once a round is over
//   0x102002 (u16) : 1 while a round is played (000B68, 002C8E)
//   0x101020, 24, 26, 2A : player 1's buttons held, just pressed; player 2's
//   0x101032, 34   : the buttons held and just pressed of the side at its turn (000CEC, 000E04)
//   0x101C00, 0x101E00 : the sides' blocks
//     +0x04 (u16) rounds won, two for the match, +0x06 (u16) rounds drawn (003058)
//     +0x14 (u16) what the side is at, 4 = lost (003040)
//     +0x5C (u16) the level, 0 to 59, +0x5E (u16) what counts to the next one (00AB92)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetByte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kMode = 0x100E0B, kOpponent = 0x101142, kRoundOver = 0x101120, kUp = 0x102002;
    constexpr uint32_t kSides[] = {0x101C00, 0x101E00};
    constexpr uint32_t kWon = 0x04, kDrawn = 0x06, kAt = 0x14, kLevel = 0x5C, kToNext = 0x5E;
    constexpr uint32_t kHeld[] = {0x101020, 0x101026}, kPressed[] = {0x101024, 0x10102A};
    constexpr uint32_t kTurnHeld = 0x101032, kTurnPressed = 0x101034;
    constexpr uint8_t kGame = 0x80, kTwoBoards = 0x40, kComputer = 0x20;
    constexpr uint16_t kLost = 4;
    constexpr int kOpponents = 8, kLevels = 60;
    constexpr uint32_t kMatchPc = 0x000AF4;      // an opponent, or a game, is about to come
    constexpr uint32_t kBoardsPc = 0x000AFE;     // the boards are cleared
    constexpr uint32_t kComputerOnePc = 0x000DE0; // the computer plays player 1's side
    constexpr uint32_t kComputerTwoPc = 0x000E30; // the computer plays player 2's side
    constexpr uint32_t kTurnTakenPc = 0x000E02;

    uint8_t Mode(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, kMode) & kGame) != 0 ? Byte(b, kMode) : uint8_t{0};
    }
    bool InMatch(const Board &b) {
        return (Mode(b) & kTwoBoards) != 0;
    }
    bool Up(const Board &b) {
        return Word(b, kUp) == 1 && Word(b, kRoundOver) == 0 && Word(b, kSides[0] + kAt) < kLost && Word(b, kSides[1] + kAt) < kLost;
    }
    // (the frame a side loses in is no longer a round's: the moment after it, until 0x101120 says so, still counts as one,
    // so a match's end has a loser)
    bool Playing(Board &b) {
        const bool lost = Word(b, kSides[0] + kAt) == kLost || Word(b, kSides[1] + kAt) == kLost;
        return InMatch(b) && (Up(b) || (lost && Word(b, kRoundOver) == 0));
    }
    void Lives(const Board &b, int out[2]) {
        for (int side = 0; side < 2; side++) {
            out[side] = Word(b, kSides[side] + kWon) * 2 + (Word(b, kSides[side] + kAt) != kLost ? 1 : 0);
        }
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kSides[0] + kWon) + Word(b, kSides[1] + kWon) + Word(b, kSides[0] + kDrawn) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kOpponent) : 0;
    }

    // Start at: the opponents, then the levels
    int CurrentStage(const Board &b) {
        const uint8_t mode = Mode(b);
        if ((mode & kComputer) != 0) {
            return Word(b, kOpponent);
        }
        return mode != 0 && (mode & kTwoBoards) == 0 ? kOpponents + Word(b, kSides[0] + kLevel) : -1;
    }
    bool MatchComes(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kOpponents && (Mode(b) & kComputer) != 0 && Word(b, kOpponent) == 0) {
            SetWord(b, kOpponent, static_cast<uint16_t>(want));
        }
        return false;
    }
    bool BoardsCleared(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int level = sports::TargetStage(b) - kOpponents;
        if (level > 0 && level < kLevels && Mode(b) != 0 && (Mode(b) & kTwoBoards) == 0) {
            SetWord(b, kSides[0] + kLevel, static_cast<uint16_t>(level));
        }
        return false;
    }

    // A side given to a person: its buttons are read where the computer would have chosen them
    bool TurnOf(M68K &c, int side) {
        Board &b = static_cast<Board &>(c.bus);
        if (Mode(b) == 0 || (Byte(b, kMode) & (1u << side)) == 0) {
            return false;
        }
        SetWord(b, kTurnHeld, Word(b, kHeld[side]));
        SetWord(b, kTurnPressed, Word(b, kPressed[side]));
        c.pc = kTurnTakenPc;
        return true;
    }
    bool ComputerOne(M68K &c) {
        return TurnOf(c, 0);
    }
    bool ComputerTwo(M68K &c) {
        return TurnOf(c, 1);
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, kMode, static_cast<uint8_t>(Byte(b, kMode) | (1u << side)));
        }
    }

    // Stay on the level: what is cleared never counts to the next one
    void SameLevel(Board &b) {
        for (const uint32_t side : kSides) {
            if (Mode(b) != 0 && Up(b)) {
                SetWord(b, side + kToNext, 0);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kOpponents; i++) {
            f.stages.push_back("Opponent " + std::to_string(i));
        }
        for (int i = 0; i < kLevels; i++) {
            f.stages.push_back("Level " + std::to_string(i));
        }
        f.stageLabel = "Start at";
        f.stageHelp = "A new game against the computer starts at the opponent chosen, or a new game of the levels at the level chosen, and goes "
                      "on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kMatchPc, "match comes", MatchComes);
                AddHook(kBoardsPc, "boards cleared", BoardsCleared);
                AddHook(kComputerOnePc, "computer's turn, side 1", ComputerOne);
                AddHook(kComputerTwoPc, "computer's turn, side 2", ComputerTwo);
            }
        };
        f.stage = CurrentStage;
        f.aids = {{"same_level", "Stay on the level", "The level never goes up, however much you clear, so the game gets no faster.", SameLevel}};
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // The driver's own: 21 to 31 are its songs, 20 the silent one, 40 and up sounds, 0B nothing (its table at 00023F)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x21, 0x32, 0x20, 0};
        g.soundtrack.noopCmd = 0x0B;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
