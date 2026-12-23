// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Mahjong Kyo Retsuden (1990, SNK): its facts for the board and mahjong games' tools (runtime/sports.h): the opponent to
// start against, the points, the opponent's points and the time a credit buys.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100197 (u8)            : the city, 0-3 (its script command: 55, 00FCB6)
//   0x10019A (u32)           : the frames of play left of the credit (00F6F4)
//   0x100229 (u8)            : which opponent: a story script command (5F) sets it; 7 is 3 as well (00FB88)
//   0x10024A, 0x10026A (u16) : the opponent's and the player's points, in hundreds, 0 between matches (017C5E; the end: 017258)
//   0x1002F0 (u32)           : where the story's script has come to; a new game starts it at 038A3E (00F34E)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

using sports::Byte;
using sports::Long;
using sports::SetByte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kCity = 0x100197, kTimeLeft = 0x10019A, kOpponent = 0x100229, kTheirs = 0x10024A, kMine = 0x10026A, kStory = 0x1002F0;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kStoryPc = 0x00F36C; // a new game's story is about to begin
    constexpr uint32_t kNewStory = 0x038A3E;
    // Where in the script each opponent sits down to play
    constexpr uint32_t kTables[] = {0x038A80, 0x0391FC, 0x039510, 0x039D70, 0x03A09A, 0x03A6B2, 0x03AAE4};
    constexpr uint8_t kCities[] = {0, 0, 1, 1, 2, 3, 3}; // and the city
    constexpr int kOpponents = 7;
    constexpr int kKept = 300, kNearlyOut = 10;
    constexpr uint32_t kTwoMinutes = 2 * 60 * 60;
    enum Aids : unsigned { kInfinitePoints, kNearlyBroke, kInfiniteTime };

    void SetLong(Board &b, uint32_t address, uint32_t value) {
        SetWord(b, address, static_cast<uint16_t>(value >> 16));
        SetWord(b, address + 2, static_cast<uint16_t>(value));
    }

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && Byte(b, kBiosPlayers) == 1;
    }
    // (Points are signed: a big hand takes the loser below nothing)
    int Points(const Board &b, uint32_t whose) {
        return static_cast<int16_t>(Word(b, whose));
    }
    bool Playing(Board &b) {
        return InGame(b) && (Points(b, kMine) != 0 || Points(b, kTheirs) != 0);
    }
    int CurrentOpponent(const Board &b) {
        const int opponent = Byte(b, kOpponent);
        return !InGame(b) ? -1 : opponent < kOpponents ? opponent : opponent == 7 ? 3 : -1;
    }

    // Start at opponent: a new story goes straight to that table
    bool Story(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want >= 0 && want < kOpponents && Long(b, kStory) == kNewStory) {
            SetLong(b, kStory, kTables[want]);
            SetByte(b, kCity, kCities[want]);
        }
        return false;
    }

    void InfinitePoints(Board &b) {
        if (Playing(b) && Points(b, kMine) != 0 && Points(b, kMine) < kKept) {
            SetWord(b, kMine, kKept);
        }
    }
    void NearlyBroke(Board &b) {
        if (Playing(b) && Points(b, kTheirs) > kNearlyOut) {
            SetWord(b, kTheirs, kNearlyOut);
        }
    }
    void InfiniteTime(Board &b) {
        if (InGame(b) && Long(b, kTimeLeft) != 0 && Long(b, kTimeLeft) < kTwoMinutes) {
            SetLong(b, kTimeLeft, kTwoMinutes);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Opponent 1", "Opponent 2", "Opponent 3", "Opponent 4", "Opponent 5", "Opponent 6", "Opponent 7"};
        f.stageLabel = "Start at opponent";
        f.stageHelp = "A new game sits down to play the opponent chosen, past the story before it (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStoryPc, "story", Story);
            }
        };
        f.stage = CurrentOpponent;
        f.playing = Playing;
        f.aids = {{"infinite_points", "Infinite points", "Your points never run out.", InfinitePoints},
                  {"nearly_broke", "Opponent nearly broke", "The opponent has 1,000 points: one winning hand ends the match.", NearlyBroke},
                  {"infinite_time", "Infinite time", "The time a credit buys never runs out.", InfiniteTime}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xEA91, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
