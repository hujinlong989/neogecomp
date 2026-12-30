// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Stakes Winner: its facts for the sports games' toolkit (runtime/sports.h): a career that begins at any of its fifteen
// races, and a horse that never tires.
//
// Work RAM notes (68000 A6 = 0x100000; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100002 (u16) : what the game is doing: 6 the races; 0x100018 (u16) : its step: 5 the race is run
//   0x100242 (u16) : the race, 0 the first (one more at 001F44, back to 0 after 14)
//   0x10012A (8 apart) : the eight horses, two u32 each: what it is (+3E its kind, +2C its condition), and it in the race
//     (+45 (u8) the person riding it, 1 or 2, 0 nobody; +48 (u8) its strength left, 0051A8)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::Long;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kDoing = 0x100002, kStep = 0x100018, kRace = 0x100242;
    constexpr uint32_t kList = 0x10012A, kHorses = 8, kRider = 0x45, kStrength = 0x48, kMostStrength = 0x00523A;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kCardPc = 0x00F77E; // the next race's card is about to be drawn
    constexpr int kRaces = 15;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return Started(b) && Word(b, kDoing) == 6 && Word(b, kStep) == 5;
    }
    int Race(const Board &b) {
        return Started(b) && Word(b, kDoing) == 6 ? Word(b, kRace) % kRaces : -1;
    }

    // Start at race: the first race's card becomes the one chosen's
    bool Card(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kRaces && Started(b) && Word(b, kRace) == 0) {
            SetWord(b, kRace, static_cast<uint16_t>(want));
        }
        return false;
    }

    // The strength a horse can have at most, as the game looks it up (003360)
    uint8_t Most(const Board &b, uint32_t its) {
        const uint32_t at = kMostStrength + Byte(b, its + 0x3E) * 32u + (Word(b, its + 0x2C) - 1u) * 4u + 2u;
        return at < b.program.size() ? b.program[at] : 0;
    }

    // Never tired: a person's horse keeps all the strength it can have
    void NeverTired(Board &b) {
        for (uint32_t i = 0; i < kHorses && Playing(b); i++) {
            const uint32_t its = Long(b, kList + i * 8), horse = Long(b, kList + i * 8 + 4);
            if (its < 0x100000 || its >= 0x10F000 || horse < 0x100000 || horse >= 0x10F000 || Byte(b, horse + kRider) == 0) {
                continue;
            }
            const uint8_t most = Most(b, its);
            if (Byte(b, horse + kStrength) < most && most < 0x80) {
                SetByte(b, horse + kStrength, most);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kRaces; i++) {
            f.stages.push_back("Race " + std::to_string(i));
        }
        f.stageLabel = "Start at race";
        f.stageHelp = "A new game starts at the race chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kCardPc, "race card", Card);
            }
        };
        f.stage = Race;
        f.aids = {{"never_tired", "Never tired", "A player's horse keeps all its strength, however much it is whipped.", NeverTired}};
        f.playing = Playing;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x3E9B, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
