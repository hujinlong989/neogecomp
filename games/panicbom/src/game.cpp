// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Panic Bomber (1994, Eighting / Hudson): its facts for the 1v1 games' toolkit (runtime/sports.h). Alone it is nine
// opponents, one after the other (Start at opponent); of two players a match, with match replays and taking over a side.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100052 (u16) : the game's step (table at 003F1C): 2, 3 = a round is played, 6, 7 = its result, 0A = the opponent is
//                    shown
//   0x10007C (u16) : the opponent, from 0; after the ninth the game is won (002116)
//   0x1000BD (u8)  : the side that won the round
//   0x1038BC, 0x103B5E : player 1's and player 2's blocks
//     +0x84 (u8) pieces dropped, of the ten that make it faster, +0x85 (u8) how fast, 0 to 15 (009044)
//     +0x86 (u8) rounds won, two for the match (001562)
//   A side is a person's while the BIOS's player byte for it is 1 (0091F8), and the computer's if not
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
    constexpr uint32_t kStep = 0x100052, kOpponent = 0x10007C;
    constexpr uint32_t kBlocks[] = {0x1038BC, 0x103B5E};
    constexpr uint32_t kDropped = 0x84, kFaster = 0x85, kWins = 0x86;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kShownPc = 0x000E06; // the opponent is about to be shown
    constexpr int kOpponents = 9;

    bool Person(const Board &b, uint32_t side) {
        return Byte(b, kBiosPlayers + side) == 1;
    }
    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && (Person(b, 0) || Person(b, 1));
    }
    bool InMatch(const Board &b) {
        const uint16_t step = Word(b, kStep);
        return Started(b) && step >= 2 && step <= 7;
    }
    // (6 and 7 are a round's end: the winner's round is added as 7 begins, so a match's end has a winner)
    bool Playing(Board &b) {
        const uint16_t step = Word(b, kStep);
        return Started(b) && (step == 2 || step == 3 || step == 6 || step == 7);
    }
    void Lives(const Board &b, int out[2]) {
        for (int side = 0; side < 2; side++) {
            out[side] = Byte(b, kBlocks[side] + kWins);
        }
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Byte(b, kBlocks[0] + kWins) + Byte(b, kBlocks[1] + kWins) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kOpponent) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
        }
    }

    // Start at opponent: a game's first opponent becomes the one chosen
    bool Shown(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kOpponents && Started(b) && Person(b, 0) != Person(b, 1) && Word(b, kOpponent) == 0) {
            SetWord(b, kOpponent, static_cast<uint16_t>(want));
        }
        return false;
    }

    // Take your time: the pieces never fall faster than at a round's start, on a person's side
    void NoHurry(Board &b) {
        for (uint32_t side = 0; side < 2 && Playing(b); side++) {
            if (Person(b, side)) {
                SetByte(b, kBlocks[side] + kDropped, 0);
                SetByte(b, kBlocks[side] + kFaster, 0);
            }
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
                AddHook(kShownPc, "opponent shown", Shown);
            }
        };
        f.aids = {{"no_hurry", "Take your time", "Your pieces never fall faster than they do as a round starts.", NoHurry}};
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x460D, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
