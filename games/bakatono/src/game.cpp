// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Bakatono-sama Mahjong Manyuuki (1991, Monolith): its facts for the board and mahjong games' tools (runtime/sports.h):
// the stage of the journey to start at, the points and a turn's clock.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100014 (u8)            : the stage of the journey, 0-5 (a new game clears it: 0076C4)
//   0x100016 (u16)           : how far along the road; a stage begins at 035DAA's word for it (0098E0)
//   0x100040 (u16)           : the player's points, in hundreds, signed (0A to begin with; below 0 the game ends: 011EF8)
//   0x1000FC (u16)           : a turn's clock, in frames from 258 hex (007D90, 007EC8), or 4B0 to change tiles (00C91A)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

using sports::Byte;
using sports::SetByte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kStage = 0x100014, kRoad = 0x100016, kPoints = 0x100040, kTurnClock = 0x1000FC;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kNewGamePc = 0x007700; // a new game's words are being cleared, the stage and the road already
    constexpr uint32_t kDrawPc = 0x01CDCE; // a turn goes on: what to do with the tile thrown or drawn
    constexpr uint32_t kDrawKeysPc = 0x01CE1C; // (its other loop)
    constexpr uint32_t kDrawEndPc = 0x01CEBE; // (and its end)
    constexpr uint32_t kDiscardPc = 0x01D016; // which tile to throw
    constexpr uint32_t kDiscardKeysPc = 0x01D064; // (its other loop)
    constexpr uint32_t kDiscardEndPc = 0x01D13E; // (and its end)
    constexpr uint32_t kChoicePc = 0x00C9E8;  // which tiles to change
    constexpr uint32_t kRoads = 0x035DAA;     // (ROM) where on the road each stage begins
    constexpr int kStages = 6;
    constexpr int16_t kKept = 10;
    constexpr uint16_t kFullTurn = 0x258, kFullChoice = 0x4B0;
    enum Aids : unsigned { kInfinitePoints, kNoHurry };

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return InGame(b);
    }
    int CurrentStage(const Board &b) {
        return InGame(b) && Byte(b, kStage) < kStages ? Byte(b, kStage) : -1;
    }

    // Start at stage: a new game begins on the chosen stage's part of the road
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kStages) {
            const uint32_t road = kRoads + 2u * static_cast<uint32_t>(want);
            SetByte(b, kStage, static_cast<uint8_t>(want));
            SetWord(b, kRoad, static_cast<uint16_t>(b.program[road] << 8 | b.program[road + 1]));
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
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6"};
        f.stageLabel = "Start at stage";
        f.stageHelp = "A new game begins its journey at the stage chosen (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewGamePc, "newgame", NewGame);
                AddHook(kDrawPc, "draw", Turn);
                AddHook(kDrawKeysPc, "drawkeys", Turn);
                AddHook(kDrawEndPc, "drawend", Turn);
                AddHook(kDiscardPc, "discard", Turn);
                AddHook(kDiscardKeysPc, "discardkeys", Turn);
                AddHook(kDiscardEndPc, "discardend", Turn);
                AddHook(kChoicePc, "choice", Choice);
            }
        };
        f.stage = CurrentStage;
        f.playing = Playing;
        f.aids = {{"infinite_points", "Infinite points", "Your points never run out.", InfinitePoints},
                  {"no_hurry", "Take your time", "The clock of a turn never runs out.", nullptr}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xEA5C, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
