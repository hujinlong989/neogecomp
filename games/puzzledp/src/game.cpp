// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Puzzle De Pon!: its facts for the 1v1 games' toolkit (runtime/sports.h). Played alone it is 39 levels, one after the other
// (Start at level); of two players it is a match, with match replays, taking over a side and online sets.
//
// Work RAM notes (found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x1001F6 (u16) : what the game is at: 2 = a level or a round, 3 = asking to go on, 4 = between two
//   0x1001F8 (u16) : 1 = a match of rounds (VS battle), 0 = the levels
//   0x1001E4 (u16) : the level, from 0; after the 39th it is the first again (00E58C)
//   0x10020A, 0C   : rounds 1P / 2P won in the match; 0x10020E : how many were played (00B6A8)
//   0x1023B8 (u16) : 1 while the bubbles are up; 0x1080DA : nonzero once a round is over
//   0x107D24, 2A   : each side's count to the shot it takes by itself (00EDC6): +0 the number shown, +4 the frames before it
//                    first is (240)
//   0x107D76, 78   : nonzero once 1P / 2P has lost the round
//   0x107D22 (u16) : the clock, from 120 (set at 00D1E8, counted at 00E792)
#include "../../../runtime/native68k.h"
#include "../../../runtime/places.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kStep = 0x1001F6, kVersus = 0x1001F8, kLevel = 0x1001E4;
    constexpr uint32_t kWins = 0x10020A, kPlayed = 0x10020E, kUp = 0x1023B8, kOver = 0x1080DA, kLost = 0x107D76, kClock = 0x107D22;
    constexpr uint32_t kShotCount[] = {0x107D24, 0x107D2A};
    constexpr uint16_t kClockFull = 120;
    constexpr int kLevels = 39;
    // A level or a round is about to be set up (At: Puzzle De Pon! R! takes these facts in too, its code moved)
    constexpr uint32_t kSetUpPc = At(0x00D174);

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, 0x10FDB6) == 1 || Byte(b, 0x10FDB7) == 1);
    }
    bool InMatch(const Board &b) {
        return Started(b) && Byte(b, 0x10FDB6) == 1 && Byte(b, 0x10FDB7) == 1 && Word(b, kVersus) == 1;
    }
    bool Playing(const Board &b) {
        return Started(b) && Word(b, kStep) == 2 && Word(b, kUp) == 1 && Word(b, kOver) == 0 && Word(b, kLost) == 0 && Word(b, kLost + 2) == 0;
    }
    bool MatchPlaying(Board &b) {
        return InMatch(b) && Playing(b);
    }
    void Lives(const Board &b, int out[2]) {
        out[0] = Word(b, kWins);
        out[1] = Word(b, kWins + 2);
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kPlayed) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }
    int CurrentLevel(const Board &b) {
        return Started(b) && Word(b, kVersus) == 0 && Word(b, kStep) == 2 ? Word(b, kLevel) : -1;
    }

    // Start at level: a game's first level becomes the one chosen
    bool SetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kLevels && Word(b, kVersus) == 0 && Word(b, kLevel) == 0) {
            SetWord(b, kLevel, static_cast<uint16_t>(want));
        }
        return false;
    }

    // Take your time: the launcher never shoots by itself
    void NoHurry(Board &b) {
        for (const uint32_t count : kShotCount) {
            if (Playing(b) && Word(b, count + 4) > 1) {
                SetWord(b, count, 0);
                SetWord(b, count + 4, 1);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kLevels; i++) {
            f.stages.push_back("Level " + std::to_string(i));
        }
        f.stageLabel = "Start at level";
        f.stageHelp = "A new game of the levels starts at the one chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kSetUpPc, "set up", SetUp);
            }
        };
        f.stage = CurrentLevel;
        f.infiniteTime = [](Board &b) {
            if (Playing(b)) {
                SetWord(b, kClock, kClockFull);
            }
        };
        f.aids = {{"no_hurry", "Take your time", "The launcher never shoots by itself, however long you aim.", NoHurry}};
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4DC9, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
