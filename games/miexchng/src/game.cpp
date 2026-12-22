// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Money Puzzle Exchanger: its facts for the 1v1 games' toolkit (runtime/sports.h). Played alone against the computer it is seven
// opponents, one after the other (Start at stage); of two players it is a match, with match replays, taking over a side and
// online sets.
//
// Work RAM notes (found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x102226 (u8)  : what is played: 0 = alone (Solo play), 1 = against the computer, 2 and 3 = two players
//   0x1000AE (u16) : flags: bit 11 = not in play
//   0x102224 (u16) : the stage against the computer, from 0; the 7th won is the game's end (0075A2)
//   0x102EC5, 3197 : rounds 1P / 2P won in the match (00DF40, 00DEF0); 0x107554 : it is won with one more than this
//   0x102EE0 (u16) : 1P's flags: bit 8 = the round is over
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kMode = 0x102226, kFlags = 0x1000AE, kStage = 0x102224, kSide = 0x102EE0;
    constexpr uint32_t kWins[] = {0x102EC5, 0x103197};
    constexpr uint16_t kStill = 0x0800, kRoundOver = 0x0100;
    constexpr int kStages = 7;
    // A game against the computer begins: its stage has just been cleared (007416)
    constexpr uint32_t kNewGamePc = 0x00741C;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, 0x10FDB6) == 1 || Byte(b, 0x10FDB7) == 1);
    }
    bool InMatch(const Board &b) {
        return Started(b) && Byte(b, kMode) >= 2;
    }
    bool MatchPlaying(Board &b) {
        return InMatch(b) && (Word(b, kFlags) & kStill) == 0 && (Word(b, kSide) & kRoundOver) == 0;
    }
    void Lives(const Board &b, int out[2]) {
        out[0] = Byte(b, kWins[0]);
        out[1] = Byte(b, kWins[1]);
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Byte(b, kWins[0]) + Byte(b, kWins[1]) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }
    int CurrentStage(const Board &b) {
        return Started(b) && Byte(b, kMode) == 1 ? Word(b, kStage) : -1;
    }

    // Start at stage
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kStages && !(Byte(b, 0x10FDB6) == 1 && Byte(b, 0x10FDB7) == 1)) {
            SetWord(b, kStage, static_cast<uint16_t>(want));
        }
        return false;
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kStages; i++) {
            f.stages.push_back("Stage " + std::to_string(i));
        }
        f.stageLabel = "Start at stage";
        f.stageHelp = "A new game against the computer starts at the stage chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewGamePc, "new game", NewGame);
            }
        };
        f.stage = CurrentStage;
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x692E, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
