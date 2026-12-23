// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Irritating Maze: where it keeps what the tools need. A rod is taken through a maze with the trackball, against the
// clock, without touching its walls; a course is two to four mazes.
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

using sports::SetWord;
using sports::Word;

namespace {
    // The step of the game (0x24: in a maze), the course (0 Practice, 1 Novice, 2 Expert, 3 Professional) and its maze from
    // 0, the tries left and how many the cabinet gives, the courses finished (a bit each, and Practice where the cabinet has it off)
    constexpr uint32_t kStep = 0x10806C, kCourse = 0x108086, kMaze = 0x108088, kTries = 0x10808E, kTriesGiven = 0x108002, kDone = 0x108092;
    constexpr uint32_t kResumed = 0x10808A; // a try goes on from a checkpoint already reached: its time bonus is not given again
    constexpr uint32_t kTimeKept = 0x108020, kClock = 0x10A856; // the time a try from a checkpoint has, and the clock: seconds, tenths
    constexpr uint32_t kTick = 0x10A85A;   // frames towards the clock's next tenth
    constexpr uint32_t kPlace = 0x108EA6, kPlaceBefore = 0x108EAE; // where the rod is, and was a frame ago (across; down 4 and 2 on)
    constexpr uint32_t kIntroPc = 0x00C44E; // a course's introduction is over (step 0x18), or a try's
    constexpr uint32_t kReadyPc = 0x00704A; // a try is about to be made ready, by its course and maze
    constexpr uint32_t kWallPc = 0x004E16;  // D0: the rod touches a wall
    constexpr uint32_t kTrapPc = 0x004FDA;  // D0: it touches something that moves
    constexpr uint16_t kIntro = 0x18, kInMaze = 0x24;

    struct Start {
        const char *name;
        uint8_t course, maze;
    };
    constexpr Start kStarts[] = {{"Novice, maze 1", 1, 0}, {"Novice, maze 2", 1, 1}, {"Expert, maze 1", 2, 0}, {"Expert, maze 2", 2, 1},
                                 {"Expert, maze 3", 2, 2}, {"Professional, maze 1", 3, 0}, {"Professional, maze 2", 3, 1}, {"Professional, maze 3", 3, 2}};

    bool InMaze(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Word(b, kStep) == kInMaze;
    }
    bool Playing(Board &b) {
        return InMaze(b);
    }

    // Start at maze: the first course of a game is the one chosen, from the maze chosen
    const Start *First(const Board &b) {
        const int want = sports::TargetStage(b);
        return want >= 0 && want < static_cast<int>(std::size(kStarts)) && (sports::Byte(b, kDone) & ~1u) == 0 ? &kStarts[want] : nullptr;
    }
    bool Intro(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (const Start *at = First(b); at && Word(b, kStep) == kIntro) {
            SetWord(b, kCourse, at->course);
        }
        return false;
    }
    // (a try is made ready, from the checkpoint its maze begins at)
    bool Ready(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (const Start *at = First(b); at && Word(b, kCourse) == at->course && Word(b, kMaze) < at->maze) {
            SetWord(b, kMaze, at->maze);
            SetWord(b, kResumed, 1);
            SetWord(b, kTimeKept, Word(b, kClock)); // (the time a try from here gets)
            SetWord(b, kTimeKept + 2, 0);
        }
        return false;
    }

    void InfiniteTime(Board &b) {
        if (InMaze(b)) {
            SetWord(b, kTick, 0);
        }
    }
    void InfiniteTries(Board &b) {
        if (InMaze(b) && Word(b, kTries) < Word(b, kTriesGiven)) {
            SetWord(b, kTries, Word(b, kTriesGiven));
        }
    }

    // No shock: the rod is put back where it was, as the game's own practice course does
    bool Touch(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, 2) && (c.d[0] & 0xFFFFu) != 0 && InMaze(b)) {
            SetWord(b, kPlace, Word(b, kPlaceBefore));
            SetWord(b, kPlace + 4, Word(b, kPlaceBefore + 2));
            c.d[0] = 0;
        }
        return false;
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (const Start &s : kStarts) {
            f.stages.push_back(s.name);
        }
        f.stageLabel = "Start at maze";
        f.stageHelp = "A game's first course is the one chosen here, from the maze chosen (Off: the course you pick, from its first maze).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kIntroPc, "a course's introduction over", Intro);
                AddHook(kReadyPc, "a try made ready", Ready);
                AddHook(kWallPc, "a wall touched", Touch);
                AddHook(kTrapPc, "a trap touched", Touch);
            }
        };
        f.playing = Playing;
        f.aids = {{"no_hurry", "Infinite time", "The clock stands still in the maze.", InfiniteTime},
                  {"infinite_tries", "Infinite tries", "A shock never costs a try.", InfiniteTries},
                  {"invincible", "Invincibility", "Touching a wall or a trap stops the rod and gives no shock.", nullptr}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // (MAKOTO's driver: the music's own numbers, and the sounds' after a command for each kind of them)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x21, 0x35, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0A | 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.soundtrack.effects = 1u << (0x32 - 0x21) | 1u << (0x33 - 0x21); // (sounds, after 0F, which without a number stops the music)
        g.soundtrack.prefixFadeCmd = 0x0A;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
