// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Chibi Maruko-chan Deluxe Quiz (1995, Takara): its facts for the quiz games' tools (runtime/sports.h).
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x101300, 0x101400       : the players: +0 (u16) in play, +2 (u16) how many of the three can still answer, +4, +6, +8
//                              (u8 each) which of them are out, +26 (u16) the question is answered
//   0x100316 (u16)           : the round, from 0; 0x10031C (u16) : a bit for each of the eight skills already won
//   0x100400 (u16)           : a question's step; 0x10041E (u16) : answers are open, 0x100420 (u16) : it was answered right
//   0x100408 (u16)           : how many answers there are, 2-4 (their buttons: 0069F0); 0x10040C (u16) : which answer is right, from 1
//   0x10042A, 0x10042C (u16) : the frames until the clock's next lamp goes out, and how many there are to each (002EFE)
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
    constexpr uint32_t kPlayers = 0x101300, kPlayerSize = 0x100, kLives = 2, kOut = 4, kAnswered = 0x26;
    constexpr uint32_t kQuestionStep = 0x100400, kOpen = 0x10041E, kRightGiven = 0x100420, kAnswers = 0x100408, kRight = 0x10040C;
    constexpr uint32_t kLampFrames = 0x10042A, kFramesALamp = 0x10042C;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6, kBiosPressed = 0x10FD97;
    // A player's buttons (A5 the player) are about to be read as an answer: to a question, in a skill's round
    constexpr uint32_t kAnswerPc = 0x0068B8, kSkillAnswerPc = 0x004F02;
    constexpr uint32_t kSkillAnswerList = 0x005042, kAnswerLists = 0x0069F0; // for each number of answers, which one each set of buttons is
    constexpr uint32_t kRound = 0x100316, kWon = 0x10031C;
    constexpr uint32_t kRoundPc = 0x0053C8; // a round begins
    constexpr int kRounds = 8;
    constexpr uint16_t kFullLives = 3;
    enum Aids : unsigned { kInfiniteLives, kInfiniteTime, kAnyAnswer };

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return InGame(b);
    }

    int CurrentRound(const Board &b) {
        return InGame(b) && Word(b, kRound) < kRounds ? Word(b, kRound) : -1;
    }

    // Start at round: a new game's first round is about to begin; the skills before the chosen one count as won
    bool RoundBegins(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kRounds && InGame(b) && Word(b, kRound) == 0 && Word(b, kWon) == 0) {
            SetWord(b, kRound, static_cast<uint16_t>(want));
            SetWord(b, kWon, static_cast<uint16_t>((1u << want) - 1));
        }
        return false;
    }

    // Any answer is right: the one given becomes the right one (LIST: which answer each set of buttons is)
    void Answer(M68K &c, uint32_t list) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t player = c.a[5] & 0xFFFFFF;
        if (sports::AidOn(b, kAnyAnswer) && InGame(b) && (player == kPlayers || player == kPlayers + kPlayerSize) &&
            Word(b, kRightGiven) == 0 && Word(b, player + kAnswered) == 0 && list + 16 <= b.program.size()) {
            const uint32_t buttons = Byte(b, Word(b, player) == 1 ? kBiosPressed : kBiosPressed + 6) >> 4;
            const uint8_t answer = buttons != 0 ? b.program[list + buttons] : 0;
            if (answer >= 1 && answer <= 4) {
                SetWord(b, kRight, answer);
            }
        }
    }
    bool QuestionAnswer(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const uint32_t answers = Word(b, kAnswers), entry = kAnswerLists + 4 * answers;
        if (answers >= 2 && answers <= 4) {
            Answer(c, static_cast<uint32_t>(b.program[entry + 1]) << 16 | static_cast<uint32_t>(b.program[entry + 2]) << 8 |
                          b.program[entry + 3]);
        }
        return false;
    }
    bool SkillAnswer(M68K &c) {
        Answer(c, kSkillAnswerList);
        return false;
    }

    // (Between two questions, as the game itself brings the three back)
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = kPlayers + side * kPlayerSize;
            if (InGame(b) && Word(b, kQuestionStep) == 0 && Word(b, player + kLives) != 0 && Word(b, player + kLives) < kFullLives) {
                SetWord(b, player + kLives, kFullLives);
                for (uint32_t one = 0; one < 3; one++) {
                    SetByte(b, player + kOut + 2 * one, 0);
                }
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (InGame(b) && Word(b, kOpen) != 0 && Word(b, kLampFrames) > 1) {
            SetWord(b, kLampFrames, Word(b, kFramesALamp));
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kRounds; i++) {
            f.stages.push_back("Round " + std::to_string(i));
        }
        f.stageLabel = "Start at round";
        f.stageHelp = "A new game begins at the round chosen, the skills before it won (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kRoundPc, "round", RoundBegins);
                AddHook(kAnswerPc, "answer", QuestionAnswer);
                AddHook(kSkillAnswerPc, "answer", SkillAnswer);
            }
        };
        f.stage = CurrentRound;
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x3EEC, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
