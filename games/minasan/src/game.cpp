// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Minna-san no Okagesama Desu (1990, Monolith): its facts for the board and mahjong games' tools (runtime/sports.h): the
// square of the board game to start on, the points and a turn's clock.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100016 (u16)           : the player's points, in hundreds (30,000 to begin with, 004992)
//   0x100018 (u8)            : the square of the board, from 0 to 60, where the game is won (0012DC)
//   0x1000CC (u16)           : a turn's clock, in frames from 2D0 hex (014DA8, 014EBC), or 4B0 to change tiles (009222)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

using sports::Byte;
using sports::SetByte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kPoints = 0x100016, kSquare = 0x100018, kTurnClock = 0x1000CC;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kWaitPc = 0x01774A; // some frames are waited out, which every part of the game does
    constexpr uint32_t kDrawPc = 0x01A80C; // a turn goes on: what to do with the tile thrown or drawn
    constexpr uint32_t kDrawKeysPc = 0x01A8E2; // (its other loop)
    constexpr uint32_t kDiscardPc = 0x01AA64; // which tile to throw
    constexpr uint32_t kDiscardKeysPc = 0x01AB6A; // (its other loop)
    constexpr uint32_t kChoicePc = 0x009232;  // which tiles to change
    constexpr uint8_t kSquares[] = {0, 10, 20, 30, 40, 50};
    constexpr int kStarts = 6;
    constexpr uint16_t kKept = 300, kFullTurn = 0x2D0, kFullChoice = 0x4B0;
    enum Aids : unsigned { kInfinitePoints, kNoHurry };

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return InGame(b);
    }
    int CurrentStart(const Board &b) {
        int start = InGame(b) ? 0 : -1;
        while (start >= 0 && start + 1 < kStarts && kSquares[start + 1] <= Byte(b, kSquare)) {
            start++;
        }
        return start;
    }

    // Start at square: a game that stands on the first square goes on from the chosen one
    bool Wait(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kStarts && InGame(b) && Byte(b, kSquare) == 0) {
            SetByte(b, kSquare, kSquares[want]);
        }
        return false;
    }
    bool Turn(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kNoHurry)) {
            SetWord(b, kTurnClock, kFullTurn);
        }
        return false;
    }

    bool Choice(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kNoHurry)) {
            SetWord(b, kTurnClock, kFullChoice);
        }
        return false;
    }

    void InfinitePoints(Board &b) {
        if (InGame(b) && static_cast<int16_t>(Word(b, kPoints)) < kKept) {
            SetWord(b, kPoints, kKept);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"The first square", "Square 10", "Square 20", "Square 30", "Square 40", "Square 50"};
        f.stageLabel = "Start at square";
        f.stageHelp = "A new game goes on from the square of the board chosen (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kWaitPc, "wait", Wait);
                AddHook(kDrawPc, "draw", Turn);
                AddHook(kDrawKeysPc, "drawkeys", Turn);
                AddHook(kDiscardPc, "discard", Turn);
                AddHook(kDiscardKeysPc, "discardkeys", Turn);
                AddHook(kChoicePc, "choice", Choice);
            }
        };
        f.stage = CurrentStart;
        f.playing = Playing;
        f.aids = {{"infinite_points", "Infinite points", "Your points never run out.", InfinitePoints},
                  {"no_hurry", "Take your time", "The clock of a turn never runs out.", nullptr}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xE072, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
