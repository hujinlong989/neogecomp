// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Football Frenzy: its facts for the sports games' toolkit (runtime/sports.h): a tournament that begins against the team
// chosen, a clock that stands still, match replays and taking over a side.
//
// Work RAM notes (68000 A5 = 0x108000; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100134 (u16) : the step: 5 a match (0FDE), 0x10CD7E (u16) : its part, 5 or more once the teams are out (4F9E)
//   0x100A56 (u8)  : bits 0 and 1 = that player plays (001502, 00150A)
//   0x100A7C (u16) : the team of the one who plays alone, 0x104382 / 0x104482 (u16) : the teams of the match (01C900)
//   0x100A68 (u16) : 1 from the coin toss on, the whole match (0x10CD7E, a play's own part, goes to 0 in each)
//   0x100A84 (u16) : 1 in a match for two; 0x100AEA (u16) : the tournament's round, 0-2
//   0x100AD8, D9 (u8) : the clock's minutes and seconds, in decimal digits; 0x100ADC bit 1 : it has run out (00163A)
//   0x100AE2 (u16) : the quarter, 0-3; 0x100B68 / 0x100C68 (u8) : the scores (00103A)
//   0x10CD80 (u16) : where the match's two teams are in the tournament's order, 0x10D4C6 (u8 each, 01CF48)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::Word;

    constexpr uint32_t kStep = 0x100134, kKickedOff = 0x100A68, kPersons = 0x100A56, kMine = 0x100A7C, kRoundOf = 0x100AEA;
    constexpr uint32_t kMinutes = 0x100AD8, kSeconds = 0x100AD9, kClockIs = 0x100ADC, kQuarter = 0x100AE2;
    constexpr uint32_t kScores[] = {0x100B68, 0x100C68};
    constexpr uint32_t kPlace = 0x10CD80, kOrder = 0x10D4C6;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kTeamsPc = 0x01CF48; // which two teams play next?
    constexpr uint32_t kTeams = 10, kInOrder = 8;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool InMatch(const Board &b) {
        return Started(b) && Word(b, kStep) >= 5 && Word(b, kStep) <= 8 && Word(b, kKickedOff) == 1;
    }
    bool Playing(Board &b) {
        return InMatch(b);
    }
    void Lives(const Board &b, int out[2]) {
        for (int side = 0; side < 2; side++) {
            out[side] = Byte(b, kScores[side]);
        }
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kQuarter) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kRoundOf) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, kPersons, static_cast<uint8_t>(Byte(b, kPersons) | (1u << side)));
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
        }
    }

    // Start against: the team chosen changes places in the tournament's order with the first opponent
    bool TeamsAsked(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        const uint32_t place = Word(b, kPlace), persons = Byte(b, kPersons) & 3u, mine = Word(b, kMine);
        if (want < 0 || want >= static_cast<int>(kTeams) || !Started(b) || (persons != 1 && persons != 2) || Word(b, kRoundOf) != 0 ||
            place + 1 >= kInOrder || mine == static_cast<uint32_t>(want)) {
            return false;
        }
        const uint32_t first = kOrder + place;
        const uint32_t other = Byte(b, first) == mine ? first + 1 : Byte(b, first + 1) == mine ? first : 0;
        if (other == 0 || Byte(b, other) == want) {
            return false;
        }
        for (uint32_t n = 0; n < kInOrder; n++) {
            if (Byte(b, kOrder + n) == want) {
                SetByte(b, kOrder + n, Byte(b, other));
                break;
            }
        }
        SetByte(b, other, static_cast<uint8_t>(want));
        return false;
    }

    // Infinite time: a quarter's clock never falls under a minute
    void InfiniteTime(Board &b) {
        if (InMatch(b) && (Byte(b, kClockIs) & 2) == 0 && Byte(b, kMinutes) == 0) {
            SetByte(b, kMinutes, 1);
            SetByte(b, kSeconds, 0);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Wolves", "Scuds", "Pitbulls", "Cobras", "Bullets", "Bisons", "Rhinos", "Vipers", "Crushers", "Hit Men"};
        f.stageLabel = "Start against";
        f.stageHelp = "A new tournament for one starts against the team chosen, unless it is your own (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kTeamsPc, "teams asked", TeamsAsked);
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x59C8, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
