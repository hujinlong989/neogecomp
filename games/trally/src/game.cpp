// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Thrash Rally: its facts for the sports games' toolkit (runtime/sports.h): a World Rally that begins at any of its five
// rounds, and a clock that waits.
//
// Work RAM notes (68000 A6 = 0x100000; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x103004 (u8)  : what the game is doing, 1 a stage is driven; 0x103005 (u8) : the rally: 0 to 4 the World Rally's rounds, 7 on the
//                    Paris-Dakar's stages, 14 the lesson (01762C, 0176FE, 0176D4)
//   0x103611 (u8)  : the clock, seconds in decimal digits; 0x103612 (u16) the 60ths left of one (017EF4)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;

    constexpr uint32_t kDoing = 0x103004, kRally = 0x103005, kSeconds = 0x103611, kLesson = 0x1034D7;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kRallyPc = 0x017630; // a World Rally is set up, its round just cleared
    constexpr int kRounds = 5;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return Started(b) && Byte(b, kDoing) == 1 && Byte(b, kLesson) == 0 && Byte(b, kSeconds) > 0;
    }
    int Round(const Board &b) {
        return Started(b) && Byte(b, kLesson) == 0 && Byte(b, kRally) < kRounds ? Byte(b, kRally) : -1;
    }

    // Start at round: the World Rally's first round becomes the one chosen
    bool RallySetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kRounds && Started(b) && Byte(b, kRally) == 0) {
            SetByte(b, kRally, static_cast<uint8_t>(want));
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
        for (int i = 1; i <= kRounds; i++) {
            f.stages.push_back("Round " + std::to_string(i));
        }
        f.stageLabel = "Start at round";
        f.stageHelp = "A new World Rally starts at the round chosen and goes on from there (Off: as the board). The Paris-Dakar starts "
                      "as the board has it.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kRallyPc, "rally set up", RallySetUp);
            }
        };
        f.stage = Round;
        f.infiniteTime = InfiniteTime;
        f.playing = Playing;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x04, 0x24, 0xFF, 0};
        g.soundtrack.noopZero = true;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
