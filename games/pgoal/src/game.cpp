// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pleasure Goal: its facts for the sports games' toolkit (runtime/sports.h): the first opponent of one's choice, a clock
// that waits, match replays, and taking over a side.
//
// Its code runs from the second megabyte of the program, at 200000 (the cartridge has the one bank).
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x104AA4, A5 (u8) : whether a person plays the left side, the right side (209380)
//   0x104AB0 (u16) : the matches of the Saurus Cup played so far
//   0x104ADE (16 x u8) : the two groups of the preliminary league, eight teams each; the opponents are those after one's
//                    own team in its group, in order (20DCEA)
//   0x104BFE, C00 (u16) : the teams of the match, left and right, as the team select has them
//   0x104C28 (u16) : the clock, in frames; 0x104C2A (u16) the time added once it is out (211566)
//   0x104BD2 (u16) : 1 from the "versus" picture to the end of the match (00 at the selects)
//   0x1069C8, CA (u16) : the goals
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

    constexpr uint32_t kPersons = 0x104AA4, kPlayed = 0x104AB0, kGroups = 0x104ADE, kTeamOf = 0x104BFE;
    constexpr uint32_t kClock = 0x104C28, kAdded = 0x104C2A, kIsOn = 0x104BD2, kGoals = 0x1069C8;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kPlacePc = 0x20DBE6; // where is one's own team in the groups?
    constexpr uint32_t kTeams = 16, kInGroup = 8;
    constexpr uint16_t kLeastTime = 2 * 60 * 8; // (the clock's "2 00")

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return Started(b) && Word(b, kIsOn) == 1 && (Word(b, kClock) != 0 || Word(b, kAdded) != 0);
    }
    void Lives(const Board &b, int out[2]) {
        for (uint32_t side = 0; side < 2; side++) {
            out[side] = Word(b, kGoals + side * 2);
        }
    }
    int Round(const Board &b) {
        return Started(b) ? 1 : 0;
    }
    int Match(const Board &b) {
        return Started(b) ? 1 + Word(b, kPlayed) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && Started(b)) {
            SetByte(b, kPersons + static_cast<uint32_t>(side), 1);
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
        }
    }

    // Start against: the team chosen changes places in the groups with the one after one's own
    bool PlaceAsked(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        const uint32_t mine = Word(b, kTeamOf + (Byte(b, kPersons) != 0 ? 0u : 2u));
        if (want < 0 || want >= static_cast<int>(kTeams) || !Started(b) || Word(b, kPlayed) != 0 || mine == static_cast<uint32_t>(want)) {
            return false;
        }
        uint32_t own = kTeams, wanted = kTeams;
        for (uint32_t n = 0; n < kTeams; n++) {
            own = Byte(b, kGroups + n) == mine ? n : own;
            wanted = Byte(b, kGroups + n) == want ? n : wanted;
        }
        if (own == kTeams || wanted == kTeams) {
            return false;
        }
        const uint32_t first = (own & kInGroup) | ((own + 1) & (kInGroup - 1));
        SetByte(b, kGroups + wanted, Byte(b, kGroups + first));
        SetByte(b, kGroups + first, static_cast<uint8_t>(want));
        return false;
    }

    void InfiniteTime(Board &b) {
        if (Playing(b) && Word(b, kClock) != 0 && Word(b, kClock) < kLeastTime) {
            SetWord(b, kClock, kLeastTime);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Japan", "USA", "England", "Holland", "Korea", "Sweden", "Saudi Arabia", "Brazil",
                    "France", "Spain", "Argentina", "Germany", "Russia", "Cameroon", "Italy", "Mexico"};
        f.stageLabel = "Start against";
        f.stageHelp = "A new Saurus Cup starts against the team chosen, unless it is your own (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kPlacePc, "place asked", PlaceAsked);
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4DAC, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
