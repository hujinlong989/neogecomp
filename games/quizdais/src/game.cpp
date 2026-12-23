// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Quiz Daisousa Sen: The Last Count Down (1991, SNK): its facts for the quiz games' tools (runtime/sports.h): a story, or
// a board game (Start at scene: the 18 scenes it can begin at), the lives, the clock and the answers.
//
// Work RAM notes (68000 A5 = 0x108000; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x1001FC (u16)           : what runs: 7 the game
//   0x1059F8 (u16)           : 0 the board game, 1 the story; 0x105A4C (u16) : its scene, 0-27 (the tables at
//                              0086BC, 0086F8), of which it begins at those listed at 008A70, 008A94 alone
//   0x102200, 0x102300       : the players: +0 (u8) in play, +B2 (u16) lives
//   0x105A6B (u8)            : a question's step: 4 the clock counts; 0x105AE0 (u16) : its seconds, 0x105ADE (u16) : the frames
//                              left of this one
//   0x105A72 (u8)            : how many answers there are; 0x105A8E (u8) : which one is right, from 0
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
    constexpr uint32_t kRuns = 0x1001FC, kStory = 0x1059F8, kScene = 0x105A4C, kPlayers = 0x102200, kPlayerSize = 0x100, kLives = 0xB2;
    constexpr uint32_t kQuestionStep = 0x105A6B, kFramesLeft = 0x105ADE, kAnswers = 0x105A72, kRight = 0x105A8E;
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint32_t kChosenPc = 0x008490;   // the story or the board game was chosen: it begins
    constexpr uint32_t kAnswerPc = 0x00F110;   // a player's buttons (D0) are about to be read as an answer
    constexpr uint32_t kButtonTable = 0x00FD96; // which answer each set of buttons is
    constexpr uint16_t kGame = 7, kFullLives = 3;
    constexpr uint8_t kCounting = 4;
    constexpr int kScenes = 18;
    constexpr uint8_t kBegins[2][kScenes] = {{0, 3, 5, 7, 10, 11, 14, 15, 17, 18, 19, 22, 23, 24, 25, 26, 27, 27},
                                             {0, 3, 5, 7, 8, 9, 11, 13, 14, 15, 18, 21, 22, 23, 24, 25, 26, 27}};
    enum Aids : unsigned { kInfiniteLives, kInfiniteTime, kAnyAnswer };

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && Word(b, kRuns) == kGame;
    }
    bool Playing(Board &b) {
        return InGame(b);
    }
    int CurrentScene(const Board &b) {
        if (!InGame(b)) {
            return -1;
        }
        const uint8_t *begins = kBegins[Word(b, kStory) != 0 ? 1 : 0];
        int scene = 0;
        while (scene + 1 < kScenes && begins[scene + 1] <= Word(b, kScene)) {
            scene++;
        }
        return scene;
    }

    // Start at scene: the story, or the board game, begins at the scene chosen
    bool Chosen(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kScenes) {
            SetWord(b, kScene, kBegins[Word(b, kStory) != 0 ? 1 : 0][want]);
        }
        return false;
    }

    // Any answer is right: the one given becomes the right one
    bool Answer(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t buttons = c.d[0] >> 4 & 0xF;
        if (sports::AidOn(b, kAnyAnswer) && buttons != 0 && InGame(b)) {
            const uint8_t answer = b.program[kButtonTable + buttons];
            if (answer < Byte(b, kAnswers)) {
                SetByte(b, kRight, answer);
            }
        }
        return false;
    }

    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = kPlayers + side * kPlayerSize, lives = Word(b, player + kLives);
            if (InGame(b) && Byte(b, player) != 0 && lives != 0 && lives < kFullLives) {
                SetWord(b, player + kLives, kFullLives);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (InGame(b) && Byte(b, kQuestionStep) == kCounting && Word(b, kFramesLeft) != 0) {
            SetWord(b, kFramesLeft, 60);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kScenes; i++) {
            f.stages.push_back("Scene " + std::to_string(i));
        }
        f.stageLabel = "Start at scene";
        f.stageHelp = "A new story, or board game, begins at the scene chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kChosenPc, "chosen", Chosen);
                AddHook(kAnswerPc, "answer", Answer);
            }
        };
        f.stage = CurrentScene;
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5CAD, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
