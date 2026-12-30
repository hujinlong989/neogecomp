// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Soccer Brawl: its facts for the sports games' toolkit (runtime/sports.h): a league that begins against the team
// chosen, a clock that stands still, match replays and taking over a side.
//
// Work RAM notes (68000 A5 = 0x108000; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x10D708, 0x10D70A (u16) : the places on the team select each side has taken, FFFF none yet (00E328, 00E380);
//                              0x10D704 : where the second side's cursor is
//   0x10B22B (u8)  : the league's matches played before this one
//   0x10BDB8, B9 (u8) : the clock's minutes and seconds, in decimal digits (00D280), 0x10BDB6 (u16) : what it starts from
//   0x10B3A2, 0x10B3A4 (u8) : the goals (00C4EE, 00C4C8), in decimal digits
//   0x10FDB6, 0x10FDB7 (u8) : 1 = that side is a person's: the game asks the system ROM's own (010304)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kTaken[] = {0x10D708, 0x10D70A}, kCursor = 0x10D704, kPlayed = 0x10B22B;
    constexpr uint32_t kMinutes = 0x10BDB8, kSeconds = 0x10BDB9, kStartsFrom = 0x10BDB6;
    constexpr uint32_t kGoals[] = {0x10B3A2, 0x10B3A4};
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kTakenPc = 0x00E2DC; // both teams are chosen
    constexpr int kTeams = 8;

    bool Person(const Board &b, uint32_t side) {
        return Byte(b, kBiosPlayers + side) == 1;
    }
    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && (Person(b, 0) || Person(b, 1));
    }
    bool InMatch(const Board &b) {
        return Started(b) && Word(b, kStartsFrom) != 0 && Word(b, kMinutes) != 0;
    }
    bool Playing(Board &b) {
        return InMatch(b);
    }
    void Lives(const Board &b, int out[2]) {
        for (int side = 0; side < 2; side++) {
            const uint8_t goals = Byte(b, kGoals[side]);
            out[side] = (goals >> 4) * 10 + (goals & 15);
        }
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 + Byte(b, kPlayed) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
        }
    }

    // Start against: the first team the computer takes is the one chosen
    bool TeamsTaken(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want < 0 || want >= kTeams || !Started(b) || Person(b, 0) == Person(b, 1) || Byte(b, kPlayed) != 0) {
            return false;
        }
        const uint32_t computer = Person(b, 0) ? 1 : 0;
        if (Word(b, kTaken[1 - computer]) != want) {
            SetWord(b, kTaken[computer], static_cast<uint16_t>(want));
            if (computer == 1) {
                SetWord(b, kCursor, static_cast<uint16_t>(want));
            }
        }
        return false;
    }

    // Infinite time: a match's clock never falls under a minute
    void InfiniteTime(Board &b) {
        if (InMatch(b) && Byte(b, kMinutes) == 0) {
            SetByte(b, kMinutes, 1);
            SetByte(b, kSeconds, 0);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"USA", "Germany", "England", "Spain", "Brazil", "Japan", "Italy", "Korea"};
        f.stageLabel = "Start against";
        f.stageHelp = "A new game for one starts against the team chosen, unless it is your own (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kTakenPc, "teams taken", TeamsTaken);
            }
        };
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xD66F, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
