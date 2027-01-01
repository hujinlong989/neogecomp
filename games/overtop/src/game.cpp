// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Over Top: its facts for the sports games' toolkit (runtime/sports.h): a race that begins at any course, and a clock that waits.
//
// Work RAM notes (68000 A6 = 0x108000; from the game's 68000 code, checked in RAM logs of scripted races):
//   0x10B000 (u8)  : what the game is doing, 4 a race is driven
//   0x10B002 (u8)  : the course: 6 the first, then 0, 1, 2, 3, 4, 5 and 7 (the table at 009244); 0x10B0F5 the one the game began at
//   0x10B004 (u8)  : the clock, seconds in decimal digits; 0x10B005 (u8) the frames left of one (008D9A)
//   0x104800 + 0x80 a car: +0x40 and +0x42 (u16) the way it faces and goes, 0x4000 to the turn, 0 up the screen
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;

    constexpr uint32_t kDoing = 0x10B000, kCourse = 0x10B002, kFirstCourse = 0x10B0F5, kSeconds = 0x10B004;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kGamePc = 0x007BC4; // a new game's first course has been set
    constexpr uint32_t kRacePc = 0x007C78; // the cars are on the road
    constexpr uint32_t kCars = 0x104800, kCarSize = 0x80, kFaces = 0x40;
    constexpr int kCourses = 8;
    constexpr uint8_t kOrder[kCourses] = {6, 0, 1, 2, 3, 4, 5, 7};

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return Started(b) && Byte(b, kDoing) == 4 && Byte(b, kSeconds) > 0;
    }
    int Course(const Board &b) {
        for (int i = 0; Started(b) && Byte(b, kDoing) == 4 && i < kCourses; i++) {
            if (Byte(b, kCourse) == kOrder[i]) {
                return i;
            }
        }
        return -1;
    }

    // Start at course: the game's first course becomes the one chosen
    bool GameSetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kCourses && Byte(b, kBiosMode) == 2) {
            SetByte(b, kCourse, kOrder[want]);
            SetByte(b, kFirstCourse, kOrder[want]);
        }
        return false;
    }

    // The cars start as on the first course, which runs to the right; the others are come upon driving up the screen
    bool RaceSetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kCourses && Byte(b, kBiosMode) == 2 && Byte(b, kCourse) == kOrder[want]) {
            for (uint32_t car = kCars; car < kCars + 4 * kCarSize; car += kCarSize) {
                for (uint32_t i = 0; i < 4; i++) {
                    SetByte(b, car + kFaces + i, 0);
                }
            }
        }
        return false;
    }

    void InfiniteTime(Board &b) {
        if (Playing(b) && Byte(b, kSeconds) < 0x20) {
            SetByte(b, kSeconds, 0x20);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kCourses; i++) {
            f.stages.push_back("Course " + std::to_string(i));
        }
        f.stageLabel = "Start at course";
        f.stageHelp = "A new game starts at the course chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kGamePc, "game set up", GameSetUp);
                AddHook(kRacePc, "race set up", RaceSetUp);
            }
        };
        f.stage = Course;
        f.infiniteTime = InfiniteTime;
        f.playing = Playing;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Adk, 0x86D6, 0, 0, 0, 0xFF, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
