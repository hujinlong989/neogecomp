// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pop 'n Bounce: its facts for the 1v1 games' toolkit (runtime/sports.h). Played alone it is sixteen stages, one after the other
// (Start at stage); of two players it is a match, with match replays, taking over a side and online sets.
//
// Work RAM notes (found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x101002 (u8)  : who plays: bit 0 = 1P, bit 1 = 2P; both = a match
//   0x10820E (u16) : the stages cleared played alone; the 16th is the game's end (004526)
//   0x108270, 72   : rounds 1P / 2P won in the match (005274, 00533E)
//   0x10823C, 4A   : 1P's / 2P's balls left
//   0x10829C (u8)  : FF = the round is over
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kPlayers = 0x101002, kStage = 0x10820E, kWins = 0x108270, kOver = 0x10829C;
    constexpr uint32_t kBalls[] = {0x10823C, 0x10824A};
    constexpr int kStages = 16;
    // A new game's stage has just been cleared (00551E)
    constexpr uint32_t kNewGamePc = 0x005524;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, 0x10FDB6) == 1 || Byte(b, 0x10FDB7) == 1);
    }
    bool InMatch(const Board &b) {
        return Started(b) && Byte(b, kPlayers) == 3;
    }
    bool MatchPlaying(Board &b) {
        return InMatch(b) && Byte(b, kOver) == 0;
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
    int CurrentStage(const Board &b) {
        return Started(b) && !InMatch(b) ? Word(b, kStage) : -1;
    }

    // Balls to spare
    void KeepBalls(Board &b) {
        for (int side = 0; side < 2; side++) {
            if (Started(b) && Byte(b, 0x10FDB6 + static_cast<uint32_t>(side)) == 1 && Word(b, kBalls[side]) < 2) {
                SetWord(b, kBalls[side], 2);
            }
        }
    }

    // Start at stage
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kStages) {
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
        f.stageHelp = "A new game played alone starts at the stage chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewGamePc, "new game", NewGame);
            }
        };
        f.stage = CurrentStage;
        f.aids = {{"keep_balls", "Balls to spare", "A lost ball is always followed by another.", KeepBalls}};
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
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x20, 0x40, 0x0B, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
