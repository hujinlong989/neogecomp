// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Shogi no Tatsujin: Master of Syougi (1995, ADK): its facts for the board games' tools (runtime/sports.h): the round of
// the tournament to start at and the thinking time.
//
// Work RAM notes (from the game's 68000 code, whose a6 is 0x108000; checked in RAM logs of scripted games):
//   0x10B000 (u8)            : the part of the game: 1 a match being played (4 its settings, 2 after it)
//   0x10B060, 0x10B070       : the first and second player's thinking time: minutes, seconds (u16), frames (u8) (0320EC)
//   0x10B0AC (u8)            : the round of the tournament, 0-2 (02E72C); a new game clears it
//   0x10B209 (u8)            : a bit for each person playing
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

using sports::Byte;
using sports::Long;
using sports::SetByte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kPart = 0x10B000, kRound = 0x10B0AC, kPersons = 0x10B209;
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint32_t kDrawPc = 0x03F034;  // the tournament's draw, after the first opponent is chosen
    constexpr uint32_t kClockPc = 0x0320EC; // a player's thinking time (a3) goes down
    constexpr uint32_t kFrames = 4;
    constexpr uint8_t kPlayed = 1, kFullSecond = 0x3C;
    constexpr int kRounds = 3;
    enum Aids : unsigned { kNoHurry };

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2;
    }
    bool Playing(Board &b) {
        return Started(b) && Byte(b, kPart) == kPlayed;
    }
    int CurrentRound(const Board &b) {
        return Started(b) && Byte(b, kPersons) != 0 && Byte(b, kRound) < kRounds ? Byte(b, kRound) : -1;
    }

    // Start at round: a new tournament's first match is that round's
    bool Draw(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kRounds && Byte(b, kRound) == 0) {
            SetByte(b, kRound, static_cast<uint8_t>(want));
        }
        return false;
    }
    bool Clock(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kNoHurry)) {
            SetByte(b, c.a[3] + kFrames, kFullSecond);
        }
        return false;
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"The first round", "The semi-final", "The final"};
        f.stageLabel = "Start at round";
        f.stageHelp = "A new tournament begins at the round chosen (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kDrawPc, "draw", Draw);
                AddHook(kClockPc, "clock", Clock);
            }
        };
        f.stage = CurrentRound;
        f.playing = Playing;
        f.aids = {{"no_hurry", "Take your time", "The thinking time stands still.", nullptr}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Adk, 0x755A, 0, 0, 0, 0xFF, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
