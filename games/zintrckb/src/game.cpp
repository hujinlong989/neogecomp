// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Zintrick (1996, ADK): its facts for the 1v1 games' toolkit (runtime/sports.h). Alone it is a run of opponents, one after
// the other (Start at opponent); of two players a match, with match replays and taking over a side.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x10BF91 (u8)  : what is shown: 0E = a match, 03 = continue?; 0x10B004 (u8) : the game's step, 3 = a match is played
//   0x10B6BE (u8)  : the opponent, from 0 (058E14 chooses who it is); 0x10B6B0 : who has been met
//   0x10B582, 83   : each player's, 1 = a person's side; 0x10B580, 81 : 1 = the computer's
//   0x10C400, 0x10C480 : each side's match: +15 (u8) its result, 1 won, 2 lost, 3 both (0129CA)
//   0x10C418 (s16) : the clock, from 100 and below 0 as it has run out (011D0C)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetByte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kShown = 0x10BF91, kStep = 0x10B004, kOpponent = 0x10B6BE;
    constexpr uint32_t kPersons = 0x10B582, kComputers = 0x10B580;
    constexpr uint32_t kSides[] = {0x10C400, 0x10C480};
    constexpr uint32_t kResult = 0x15, kClock = 0x10C418;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kChosenPc = 0x058E14; // a lone player's next opponent is about to be chosen
    constexpr uint8_t kMatchShown = 0x0E, kMatchStep = 3;
    constexpr uint16_t kFullClock = 100;
    constexpr int kOpponents = 8;

    bool Person(const Board &b, uint32_t side) {
        return Byte(b, kBiosPlayers + side) == 1;
    }
    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && (Person(b, 0) || Person(b, 1));
    }
    bool InMatch(const Board &b) {
        return Started(b) && Byte(b, kShown) == kMatchShown && Byte(b, kStep) == kMatchStep;
    }
    bool Playing(Board &b) {
        return InMatch(b);
    }
    void Lives(const Board &b, int out[2]) {
        for (int side = 0; side < 2; side++) {
            out[side] = Byte(b, kSides[side] + kResult) & 1;
        }
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 + Byte(b, kOpponent) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
            SetByte(b, kPersons + static_cast<uint32_t>(side), 1);
            SetByte(b, kComputers + static_cast<uint32_t>(side), 0);
        }
    }

    // Start at opponent: a new game's first opponent becomes the one chosen
    bool Chosen(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kOpponents && Started(b) && Person(b, 0) != Person(b, 1) && Byte(b, kOpponent) == 0) {
            SetByte(b, kOpponent, static_cast<uint8_t>(want));
        }
        return false;
    }

    void InfiniteTime(Board &b) {
        if (InMatch(b) && Word(b, kClock) <= kFullClock) {
            SetWord(b, kClock, kFullClock);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kOpponents; i++) {
            f.stages.push_back("Opponent " + std::to_string(i));
        }
        f.stageLabel = "Start at opponent";
        f.stageHelp = "A new game for one starts against the opponent chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kChosenPc, "opponent", Chosen);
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
        g.soundtrack = {Soundtrack::Driver::Adk, 0x6863, 0, 0, 0, 0xFF, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
