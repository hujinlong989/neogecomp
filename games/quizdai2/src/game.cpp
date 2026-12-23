// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Quiz Meitantei Neo & Geo: Quiz Daisousa Sen part 2 (1992, SNK): its facts for the quiz games' tools (runtime/sports.h).
//
// Work RAM notes (68000 A5 = 0x108000; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x10093A (u16)           : the scene: 0-19 hex the first scenario's, 1A-1F what happens between them, 20-38 the second's;
//                              0x100942 (u16) : how far its script (the table at 008D90) has come
//   0x101A00, 0x101F00       : the players: +C3 (u8) the buttons just pressed, +C4 (u8) lives, three to begin with
//   0x10093E (u8), 0x10093F  : a question's seconds left, and the frames of this one so far (004B30)
//   0x100977 (u8)            : which answer is right, from 0 (compared at 003D5A)
//   0x100986 (u8)            : which buttons may answer, an index into 003D96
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
    constexpr uint32_t kPlayers = 0x101A00, kPlayerSize = 0x500, kPressed = 0xC3, kLives = 0xC4;
    constexpr uint32_t kSeconds = 0x10093E, kFrames = 0x10093F, kRight = 0x100977, kMayAnswer = 0x100986;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kAnswerPc = 0x003D34; // a player's buttons (A6 the player) are about to be read as an answer
    constexpr uint32_t kButtonAnswers = 0x003D86, kMasks = 0x003D96;
    constexpr uint32_t kScene = 0x10093A, kAt = 0x100942;
    constexpr uint32_t kScriptPc = 0x008E8C; // the scene's script goes on
    constexpr uint16_t kSecondScenario = 0x20;
    constexpr int kScenes = 25;
    constexpr uint8_t kFullLives = 3;
    enum Aids : unsigned { kInfiniteLives, kInfiniteTime, kAnyAnswer };

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return InGame(b);
    }

    int CurrentScene(const Board &b) {
        const int scene = InGame(b) ? Word(b, kScene) & 0x1F : -1;
        return scene < kScenes ? scene : -1;
    }

    // Start at scene: a scenario's first scene is about to begin; the chosen one does instead
    bool Script(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        const uint16_t scene = Word(b, kScene);
        if (want > 0 && want < kScenes && InGame(b) && (scene == 0 || scene == kSecondScenario) && Word(b, kAt) == 0) {
            SetWord(b, kScene, static_cast<uint16_t>(scene + want));
        }
        return false;
    }

    // Any answer is right: the one given becomes the right one
    bool Answer(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t player = c.a[6] & 0xFFFFFF;
        if (sports::AidOn(b, kAnyAnswer) && InGame(b) && player >= 0x100000 && player < 0x10F000) {
            const uint8_t buttons = Byte(b, player + kPressed) & b.program[kMasks + (Byte(b, kMayAnswer) & 3)] & 0xF0;
            if (buttons != 0) {
                SetByte(b, kRight, b.program[kButtonAnswers + (buttons >> 4)]);
            }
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
        if (InGame(b) && Byte(b, kSeconds) != 0) {
            SetByte(b, kFrames, 0);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kScenes; i++) {
            f.stages.push_back("Scene " + std::to_string(i));
        }
        f.stageLabel = "Start at scene";
        f.stageHelp = "The scenario picked begins at the scene chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kScriptPc, "script", Script);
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x55DE, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
