// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Baseball Stars Professional (1990, SNK): facts for the arcade sports toolkit (runtime/sports.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code). A game's sides: 0 bats in the
// inning's top, 1 in its bottom.
//   0x100018, 0x100019 (u8) : the side is a person's; with only side 1's set, 1P's controls are side 1's (002322)
//   0x100049 (BCD)          : the clock: minutes, seconds, then the frames of the second left (0020B0 counts down)
//   0x10107C (u8)           : the outs (counted at 00D1E6); 0x101080 (u8) the inning, from 1; 0x101081 (u8) 1 = its bottom
//   0x1010AC, 0x1010AD (u8) : each side's runs (00D3EA)
//   0x1010C4, 0x1010C5 (u8) : each side's team, 0 to 15 (their names are at 020279, in this order)
//   0x103800, 16 of (u8)    : the tournament's first round, a game each two: the entry in the upper four bits, its team in the
//                             lower (dealt at 018B4E); 0x10381E, 16 of (u8): the entry is a person's
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;

    constexpr uint32_t kPeople = 0x100018;
    constexpr uint32_t kClock = 0x100049;
    constexpr uint32_t kOuts = 0x10107C, kInning = 0x101080;
    constexpr uint32_t kRuns = 0x1010AC, kTeams = 0x1010C4;
    constexpr uint32_t kDraw = 0x103800, kEntries = 0x10381E;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr int kTeamCount = 16;
    // Side 0 given to 2P while 1P plays side 1: the controls stay the other way round
    constexpr uint8_t kGivenTurned = 0x81;

    constexpr uint32_t kDrawnPc = 0x018BAC;    // the tournament's first round is dealt
    constexpr uint32_t kControlsPc = 0x002322; // whose controls are whose
    constexpr uint32_t kTurnPc = 0x002336;     // ... the other way round

    bool InMatch(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1) && Byte(b, kInning) != 0 && Byte(b, kInning) < 100 &&
               (Byte(b, kPeople) | Byte(b, kPeople + 1)) != 0;
    }

    // (the whole game, the changes of side too: a match replay is one file a game)
    bool Playing(Board &b) {
        return InMatch(b);
    }

    // The side 1P's controls are
    uint32_t FirstSide(const Board &b) {
        return Byte(b, kPeople) == 0 || Byte(b, kPeople) == kGivenTurned ? 1 : 0;
    }

    void Lives(const Board &b, int out[2]) {
        const uint32_t first = FirstSide(b);
        out[0] = Byte(b, kRuns + first);
        out[1] = Byte(b, kRuns + (first ^ 1));
    }

    int Round(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }

    // (the two teams: the tournament goes on to the next one)
    int Match(const Board &b) {
        return InMatch(b) ? (Byte(b, kTeams) << 4 | Byte(b, kTeams + 1)) + 1 : 0;
    }

    // The other side to a person: the game is then one of 1P against 2P
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            const bool turned = FirstSide(b) == 1;
            const uint32_t given = kPeople + (static_cast<uint32_t>(side) ^ (turned ? 1u : 0u));
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
            if (Byte(b, given) == 0) {
                SetByte(b, given, given == kPeople ? kGivenTurned : 1);
            }
        }
    }
    bool Controls(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (Byte(b, kPeople) == kGivenTurned) {
            c.pc = kTurnPc;
            return true;
        }
        return false;
    }

    // The clock's frame never runs out, so neither does its second
    void InfiniteTime(Board &b) {
        if (InMatch(b) && (Byte(b, kClock) | Byte(b, kClock + 1)) != 0) {
            SetByte(b, kClock + 2, 0x59);
        }
    }

    void NoOuts(Board &b) {
        if (InMatch(b) && Byte(b, kOuts) < 3) {
            SetByte(b, kOuts, 0);
        }
    }

    // Start against: the tournament's first game is against the team chosen, which changes places with the one drawn
    bool Drawn(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want < 0 || want >= kTeamCount) {
            return false;
        }
        uint32_t person = 16, wanted = 16;
        for (uint32_t i = 0; i < 16; i++) {
            person = person == 16 && Byte(b, kEntries + i) != 0 ? i : person;
            wanted = (Byte(b, kDraw + i) & 15) == want ? i : wanted;
        }
        const uint32_t drawn = person ^ 1;
        if (person < 16 && wanted < 16 && wanted != person && Byte(b, kEntries + drawn) == 0 && Byte(b, kEntries + wanted) == 0) {
            const uint8_t one = Byte(b, kDraw + drawn), other = Byte(b, kDraw + wanted);
            SetByte(b, kDraw + drawn, static_cast<uint8_t>((one & 0xF0) | (other & 0x0F)));
            SetByte(b, kDraw + wanted, static_cast<uint8_t>((other & 0xF0) | (one & 0x0F)));
        }
        return false;
    }

    int Opponent(const Board &b) {
        return InMatch(b) ? Byte(b, kTeams + (FirstSide(b) ^ 1)) & 15 : -1;
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"American Dreams",      "Japan Robins",   "Brave Warriors", "Ninja Blacksox",  "World Powers",      "Ghastly Monsters",
                    "Lovely Ladies",        "SNK Crushers",   "Fabulous Superstars", "Battle Knights", "Shadow Demons", "Heavenly Bodies",
                    "Celestial Planets",    "Comic Astroboys", "Wild Flowers",  "Creative Brains"};
        f.stageLabel = "Start against";
        f.stageHelp = "A new tournament's first game is against the team chosen (Off: one the game draws). Your own team does "
                      "nothing. In the VS mode the game asks for the computer's team itself.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kDrawnPc, "the tournament drawn", Drawn);
                AddHook(kControlsPc, "whose controls", Controls);
            }
        };
        f.stage = Opponent;
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        f.aids = {{"no_outs", "No outs", "Outs do not count, so the side at bat stays at bat.", NoOuts}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xE314, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
