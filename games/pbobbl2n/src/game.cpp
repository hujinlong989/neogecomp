// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Puzzle Bobble 2: its facts for the 1v1 games' toolkit (runtime/sports.h). The puzzle game played alone is 30 rounds, the game
// against the computer twelve opponents (Start at round); of two players it is a match, with match replays, taking over a side
// and online sets.
//
// Work RAM notes (base a5 = 0x108000; found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x105826 (u16) : what is played: 0 = the puzzle game, 1 = against the computer, 2 = a match of two players (02747E)
//   0x10582A (u16) : how hard (0 = practice, three opponents only)
//   0x10582C (u16) : the round, from 0; the 30th's clearing (the 12th opponent's) is the game's end (022706)
//   0x1057CE (u16) : who won the round: FFFF while it is played (022932, 022188)
//   0x1057F4, F6   : rounds 1P / 2P won in the match (0221E2)
//   0x10D5AC, 0x96 bytes a side : the launchers: +0x6A (u16) seconds until it shoots by itself, +0x96 (u16) shots until the
//                    ceiling comes down
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <algorithm>
#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kGame = 0x105826, kHard = 0x10582A, kRound = 0x10582C, kResult = 0x1057CE, kWins = 0x1057F4;
    constexpr uint32_t kSeconds[] = {0x10D616, 0x10D6AC}, kShots[] = {0x10D642, 0x10D6D8};
    constexpr uint16_t kAlone = 0, kComputer = 1, kTwoPlayers = 2, kNobody = 0xFFFF;
    constexpr uint16_t kEnoughSeconds = 12;
    constexpr int kRounds = 30;

    // A round played alone is about to be set up from its number (the start of 022590's loop)
    constexpr uint32_t kNewRoundPc = 0x0225CC;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, 0x10FDB6) == 1 || Byte(b, 0x10FDB7) == 1);
    }

    bool InMatch(const Board &b) {
        return Started(b) && Word(b, kGame) == kTwoPlayers && Byte(b, 0x10FDB6) == 1 && Byte(b, 0x10FDB7) == 1;
    }

    bool MatchPlaying(Board &b) {
        return InMatch(b) && Word(b, kResult) == kNobody;
    }

    void Lives(const Board &b, int out[2]) {
        out[0] = Word(b, kWins);
        out[1] = Word(b, kWins + 2);
    }

    int Round(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kWins) + Word(b, kWins + 2) : 0;
    }

    int Match(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }

    int CurrentRound(const Board &b) {
        return Started(b) && Word(b, kGame) != kTwoPlayers ? Word(b, kRound) : -1;
    }

    // Start at round (the last there is, where the kind of game has fewer)
    bool NewRound(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int rounds = Word(b, kGame) == kAlone ? kRounds : Word(b, kHard) == 0 ? 3 : 12;
        const int want = std::min(sports::TargetStage(b), rounds - 1);
        if (want > 0 && Started(b) && Word(b, kGame) <= kComputer && Word(b, kRound) == 0) {
            SetWord(b, kRound, static_cast<uint16_t>(want));
        }
        return false;
    }

    // Take your time: the launcher never shoots by itself
    void NoHurry(Board &b) {
        for (const uint32_t seconds : kSeconds) {
            const uint16_t left = Word(b, seconds);
            if (Started(b) && left > 0 && left < kEnoughSeconds) {
                SetWord(b, seconds, kEnoughSeconds);
            }
        }
    }

    // Ceiling stays: a shot never is the one that brings it down
    void CeilingStays(Board &b) {
        for (const uint32_t shots : kShots) {
            const uint16_t left = Word(b, shots);
            if (Started(b) && left > 0 && left < 4) {
                SetWord(b, shots, 4);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kRounds; i++) {
            f.stages.push_back("Round " + std::to_string(i));
        }
        f.stageLabel = "Start at round";
        f.stageHelp = "A new game played alone starts at the round chosen and goes on from there (Off: as the board). Against the computer, a round is an opponent, of twelve.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewRoundPc, "new round", NewRound);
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
        // Its driver plays a song by its number, the byte after 19, and ends it with 14 19 and the number; 1A plays a sample
        // the same way. (Song 7F is none: nothing is played.)
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0, 0x00, 0, 0x20, 0x01, 0x00};
        g.soundtrack.noopCmd = 0x02;
        g.soundtrack.sampleCmd = 0x19;
        g.soundtrack.sampleBelow = 0x30;
        g.soundtrack.sampleSilent = 0x7F;
        g.soundtrack.endCmd = 0x14;
        g.soundtrack.twoParamCmds = 1u << 0x14 | 1u << 0x15;
        g.soundtrack.paramCmds = 1u << 0x0A | 1u << 0x0E | 1u << 0x17 | 1u << 0x18 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D | 1u << 0x1E;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
