// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Treasure of the Caribbean (1994, FACE; 2011, NCI and Le Cortex): its facts for the 1v1 games' toolkit (runtime/sports.h).
// Alone it is eight opponents, one after the other (Start at opponent); of two players a match, with match replays and
// taking over a side. It keeps its own credits and never asks the board's BIOS who plays.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100C78 (u8)  : the screen (the table at 007906): 0A = a match, 12 = it is paused; 0x10003C : the one that comes next, FF none
//   0x100C79 (u8)  : 0 the battle against the computer, 1 time attack, 2 versus, 3 the demonstration
//   0x100C7A, 7B   : how many sides there are, and how many of them are persons'
//   0x100C7C, 7D   : each side's character; the opponents' are 4 on
//   0x100C7E (u8)  : the opponent, from 0; past the eighth the game is won (00830E)
//   0x1024C0 (u8)  : the round's result: 1, 2 the side that won it, 3 both; 0x1024C1 : a bit for each side with a round won
//   0x1024DE (u32) : the time towards the next faster fall, one each 960 hex (005450)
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
    constexpr uint32_t kScreen = 0x100C78, kNext = 0x10003C, kMode = 0x100C79, kSides = 0x100C7A, kPersons = 0x100C7B;
    constexpr uint32_t kCharacters = 0x100C7C, kOpponent = 0x100C7E, kWinner = 0x1024C0, kWon = 0x1024C1, kTowards = 0x1024DE;
    constexpr uint32_t kChosenPc = 0x007D72; // a mode was chosen
    constexpr uint8_t kMatchScreen = 0x0A, kReadyScreen = 0x12, kPauseScreen = 0x14, kPlayerSelect = 2, kFirstCharacter = 4;
    constexpr uint8_t kBattle = 0, kVersus = 2;
    constexpr int kOpponents = 8;

    bool InMatch(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, kScreen) == kMatchScreen || Byte(b, kScreen) == kReadyScreen || Byte(b, kScreen) == kPauseScreen) && Byte(b, kSides) == 2 && Byte(b, kPersons) >= 1 &&
               (Byte(b, kMode) == kBattle || Byte(b, kMode) == kVersus);
    }
    bool Playing(Board &b) {
        return InMatch(b);
    }
    // (the last round is won with a round won already, and only its result says so)
    void Lives(const Board &b, int out[2]) {
        for (int side = 0; side < 2; side++) {
            const int bit = 1 << side;
            out[side] = ((Byte(b, kWon) & bit) != 0 ? 1 : 0) + ((Byte(b, kWinner) & bit) != 0 ? 1 : 0);
        }
    }
    int Round(const Board &b) {
        const uint8_t won = Byte(b, kWon);
        return InMatch(b) ? 1 + (won & 1) + (won >> 1 & 1) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 + Byte(b, kOpponent) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if (side == 1 && InMatch(b)) {
            SetByte(b, kPersons, 2);
        }
    }

    // Start at opponent: the battle against the computer begins at the one chosen
    bool Chosen(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kOpponents && Byte(b, kNext) == kPlayerSelect && Byte(b, kOpponent) == 0) {
            SetByte(b, kOpponent, static_cast<uint8_t>(want));
            SetByte(b, kCharacters + 1, static_cast<uint8_t>(kFirstCharacter + want));
        }
        return false;
    }

    void NoHurry(Board &b) {
        if (InMatch(b)) {
            SetWord(b, kTowards, 0);
            SetWord(b, kTowards + 2, 0);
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
        f.aids = {{"no_hurry", "Take your time", "The pieces never fall faster than they do as a match starts.", NoHurry}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x80, 0x9A, 0x10, 0};
        g.soundtrack.noopCmd = 0x20;       // (only 01, 03, 10 and those from 80 on mean anything)
        g.soundtrack.effects = 0x0003088C; // (the short ones of the table at 029B of its sound program: 82, 83, 87, 8B, 90, 91)
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
