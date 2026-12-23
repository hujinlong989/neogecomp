// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pochi and Nyaa (2003, Aiky): its facts for the 1v1 games' toolkit (runtime/sports.h). Alone it is a story of seven
// opponents (Start at stage); of two players a match, with match replays and taking over a side.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x10059C (u16)           : what runs: 3 the story, 5 a match of two players
//   0x100604 (u16)           : its step, by fours: the story's play is 38, its result 3C-44; of two players 1C-24 are a round's
//                              start and play, 28-30 and 44 its result
//   0x1005A8 (u16)           : the story's stage, from 0
//   0x1005AE (u32)           : the round's frames; its pieces fall faster at the counts listed at 032392, 2700 the first
//   0x1005BC, 0x1005BE (u16) : the rounds each side has won
//   0x1005E0 (u8)            : a bit for each side a person plays
//   0x100580, 0x100588 (u16) : each side's controls; the computer writes its own there (008A04)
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
    constexpr uint32_t kRuns = 0x10059C, kStep = 0x100604, kStage = 0x1005A8, kFrames = 0x1005AE, kPersons = 0x1005E0;
    constexpr uint32_t kWins[] = {0x1005BC, 0x1005BE}, kControls[] = {0x100580, 0x100588};
    constexpr uint32_t kStoryPc = 0x000F18;    // a story was chosen, from the beginning or from the third stage
    constexpr uint32_t kComputerPc = 0x008A04; // the computer's controls are about to be written: D0
    constexpr uint16_t kStory = 3, kTwo = 5;
    constexpr uint16_t kLimit = 2600; // (before the first count)
    constexpr int kStages = 7;

    bool InMatch(const Board &b) {
        if (!b.l.cartVectors || b.frame < 600) {
            return false;
        }
        const uint16_t step = Word(b, kStep);
        return Word(b, kRuns) == kStory ? step >= 0x38 && step <= 0x44 : Word(b, kRuns) == kTwo && step >= 0x1C && step != 0x38 && step <= 0x44;
    }
    bool Playing(Board &b) {
        return InMatch(b);
    }
    void Lives(const Board &b, int out[2]) {
        for (int side = 0; side < 2; side++) {
            out[side] = Word(b, kWins[side]);
        }
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kWins[0]) + Word(b, kWins[1]) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kStage) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, kPersons, static_cast<uint8_t>(Byte(b, kPersons) | 1 << side));
        }
    }

    // Start at stage: a new story begins at the one chosen
    bool Story(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want >= 0 && want < kStages && Word(b, kRuns) == kStory) {
            SetWord(b, kStage, static_cast<uint16_t>(want));
        }
        return false;
    }

    // A side given to a person keeps that person's controls
    bool Computer(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t controls = c.Read(c.a[6] + 0x14, 4);
        for (uint32_t side = 0; side < 2; side++) {
            if (controls == kControls[side] && (Byte(b, kPersons) >> side & 1) != 0) {
                c.d[0] = Word(b, controls);
            }
        }
        return false;
    }

    void NoHurry(Board &b) {
        if (InMatch(b) && Word(b, kFrames) == 0 && Word(b, kFrames + 2) > kLimit) {
            SetWord(b, kFrames + 2, kLimit);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kStages; i++) {
            f.stages.push_back("Stage " + std::to_string(i));
        }
        f.stageLabel = "Start at stage";
        f.stageHelp = "A new story begins at the stage chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStoryPc, "story", Story);
                AddHook(kComputerPc, "the computer's controls", Computer);
            }
        };
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.aids = {{"no_hurry", "Take your time", "The pieces never fall faster than they do as a round starts.", NoHurry}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6027, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
