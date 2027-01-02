// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Quiz King of Fighters (1995, Saurus): its facts for the quiz games' tools (runtime/sports.h): the board to start on, the
// lives, the clock and the answers.
//
// Work RAM notes (68000 A5 = 0x108000; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x101500, 0x101580       : the players: +0A (u8) lives, three to begin with and five at most
//   0x104465 (u8)            : bits 0, 1 = players 1 and 2 may answer; 0x103C56, 0x103C58 (u16) : their clocks, either 40 hex
//                              frames a second below 140, or the seconds above a byte of frames
//   0x10446B (u8)            : which answer is right, from 0
//   0x103C14 (u16)           : the screen (8, C, 10 hex = the three boards, 14 hex = what follows them), 0x103C16 (u16) its part
//                              (1C hex = the first board's map, 0 = another board's beginning), 0x103C18 (u16) the part's step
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
    constexpr uint32_t kPlayers = 0x101500, kPlayerSize = 0x80, kLives = 0x0A;
    constexpr uint32_t kMayAnswer = 0x104465, kClocks[] = {0x103C56, 0x103C58}, kRight = 0x10446B;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    // An answer (D0, from 1) is about to be marked
    constexpr uint32_t kAnswerPc = 0x010400, kAnswer2Pc = 0x0104EC, kAnswer3Pc = 0x0108E6;
    constexpr uint32_t kScreen = 0x103C14, kPart = 0x103C16, kStep = 0x103C18, kPartTime = 0x103C28, kNextScreen = 0x10EF14;
    constexpr uint32_t kScreenPc = 0x00046A; // the screen's own code is about to run
    constexpr uint16_t kFirstBoard = 0x08, kMapPart = 0x1C;
    constexpr int kBoards = 4;
    constexpr uint8_t kFullLives = 3;
    enum Aids : unsigned { kInfiniteLives, kInfiniteTime, kAnyAnswer };

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return InGame(b);
    }

    int CurrentBoard(const Board &b) {
        const uint16_t screen = Word(b, kScreen);
        return InGame(b) && screen >= kFirstBoard && screen < kFirstBoard + 4 * kBoards ? (screen - kFirstBoard) / 4 : -1;
    }

    // Start at board: the first board's map is about to be drawn; the chosen board begins instead, as after a board is won
    bool Screen(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kBoards && InGame(b) && Word(b, kScreen) == kFirstBoard && Word(b, kPart) == kMapPart &&
            Word(b, kStep) == 0) {
            const uint16_t screen = static_cast<uint16_t>(kFirstBoard + 4 * want);
            SetWord(b, kScreen, screen);
            SetWord(b, kNextScreen, screen);
            SetWord(b, kPart, 0);
            SetWord(b, kPartTime, 0);
        }
        return false;
    }

    // Any answer is right: the one given becomes the right one
    bool Answer(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint8_t answer = static_cast<uint8_t>(c.d[0]);
        if (sports::AidOn(b, kAnyAnswer) && answer >= 1 && answer <= 4 && InGame(b)) {
            SetByte(b, kRight, static_cast<uint8_t>(answer - 1));
        }
        return false;
    }

    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t lives = kPlayers + side * kPlayerSize + kLives;
            if (InGame(b) && Byte(b, lives) != 0 && Byte(b, lives) < kFullLives) {
                SetByte(b, lives, kFullLives);
            }
        }
    }
    void InfiniteTime(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint16_t clock = Word(b, kClocks[side]);
            if (InGame(b) && (Byte(b, kMayAnswer) & 3) != 0 && ((clock < 0x140 && (clock & 0x3F) != 0) || (clock >= 0x200 && (clock & 0xFF) != 0))) {
                SetWord(b, kClocks[side], static_cast<uint16_t>((clock & (clock < 0x140 ? 0xFFC0 : 0xFF00)) | 0x30));
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Board 1", "Board 2", "Board 3", "The tournament"};
        f.stageLabel = "Start at board";
        f.stageHelp = "A new game goes on at the board chosen once the fighter is picked (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kScreenPc, "screen", Screen);
                AddHook(kAnswerPc, "answer", Answer);
                AddHook(kAnswer2Pc, "answer", Answer);
                AddHook(kAnswer3Pc, "answer", Answer);
            }
        };
        f.stage = CurrentBoard;
        f.playing = Playing;
        f.aids = {{"infinite_lives", "Infinite lives", "Wrong answers never end the game.", InfiniteLives},
                  {"infinite_time", "Infinite time", "The clock of a question never runs out.", InfiniteTime},
                  {"any_answer", "Any answer is right", "Whichever answer is given counts as the right one.", nullptr}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6087, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
