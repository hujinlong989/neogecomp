// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ghostlop (1996, Data East): its facts for the 1v1 games' toolkit (runtime/sports.h). Alone it is a story of eight stages,
// each a match against the computer (Start at stage); of two players a match, with match replays and taking over a side.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x10D950 (u16) : the game's step: 4 = a match, 0A = the story before one, 0E = the choice of a mode, 14 = the beginning
//   0x10D932 (u16) : the place in the story, a tree: its stages begin at 0, 1, 2, 4, 8, 12, 20 and 28 (00DD32), and past 2B
//                    it is told (00E222); 0x10D976 : the same, kept for a continue
//   0x10D87A (u16) : who plays: 1, 2 = one player and the computer, 3 = both; 0x100080, 81 : each player's, 1 = a person
//   0x10D94C, 4E   : the rounds each side may still lose; 0x10D93A : rounds played; 0x10D872 : a round's result, 1 to 4
//   0x10C846, 47   : the clock's two digits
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
    constexpr uint32_t kStep = 0x10D950, kPlace = 0x10D932, kWho = 0x10D87A, kPersons = 0x100080;
    constexpr uint32_t kLeft[] = {0x10D94C, 0x10D94E};
    constexpr uint32_t kRounds = 0x10D93A, kClock = 0x10C846, kBiosMode = 0x10FDAF;
    constexpr uint32_t kStoryPc = 0x00E17E; // the story's next match is about to be told
    constexpr uint16_t kMatchStep = 4;
    constexpr uint16_t kPlaces[] = {0, 1, 2, 4, 8, 12, 20, 28};
    constexpr int kStages = 8;

    bool Person(const Board &b, uint32_t side) {
        return Byte(b, kPersons + side) == 1;
    }
    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && (Person(b, 0) || Person(b, 1));
    }
    bool InMatch(const Board &b) {
        return Started(b) && Word(b, kStep) == kMatchStep && Word(b, kWho) != 0;
    }
    bool Playing(Board &b) {
        return InMatch(b);
    }
    void Lives(const Board &b, int out[2]) {
        for (int side = 0; side < 2; side++) {
            out[side] = 10 - Word(b, kLeft[1 - side]);
        }
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kRounds) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kPlace) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, kPersons + static_cast<uint32_t>(side), 1);
            SetWord(b, kWho, Person(b, 0) && Person(b, 1) ? 3 : static_cast<uint16_t>(side + 1));
        }
    }

    // Start at stage: a new story begins at the first place of the stage chosen
    bool Story(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kStages && Started(b) && Person(b, 0) != Person(b, 1) && Word(b, kPlace) == 0) {
            SetWord(b, kPlace, kPlaces[want]);
        }
        return false;
    }

    void InfiniteTime(Board &b) {
        if (InMatch(b) && Word(b, kClock) != 0) {
            SetWord(b, kClock, 0x0909);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kStages; i++) {
            f.stages.push_back("Stage " + std::to_string(i));
        }
        f.stageLabel = "Start at stage";
        f.stageHelp = "A new story for one begins at the stage chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStoryPc, "story", Story);
            }
        };
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::DataEast, 0x7100, 0, 0, 0, 0x15, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
