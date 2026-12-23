// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Stakes Winner 2: its facts for the sports games' toolkit (runtime/sports.h): the race a new game starts at, and a horse
// that never tires.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x108208 (u16) : the step of the program of races (12 bytes a step at 026C34: what comes next, the races on offer);
//                    FFFF before a game. The programs start at 00, 1F, 3E, 5D (31 steps), 7C, 8D, 9E and AF (17 steps)
//   0x108216 (u16) : the first step of the program being played (0277CA)
//   0x1089A0 (8 x 1BE) : the horses of the race: +07 nonzero once it has finished, +42 (u16) the strength left, about
//                    EA00 at the start, +F0 whose it is: 1 or 2 a player, 0 the computer (031346, 027604)
//   0x109798 (u8)  : 1 while a race is on
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"
#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kStep = 0x108208, kRacing = 0x109798;
    constexpr uint32_t kHorse = 0x1089A0, kHorseSize = 0x1BE, kHorses = 8, kDone = 0x07, kStrength = 0x42, kWhose = 0xF0;
    constexpr uint16_t kFull = 0xEA00;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kProgramPc = 0x0277CA; // a new game's program of races has been picked
    constexpr uint16_t kPrograms[] = {0x00, 0x1F, 0x3E, 0x5D, 0x7C, 0x8D, 0x9E, 0xAF, 0xC0};
    constexpr int kRaces = 15;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return Started(b) && Byte(b, kRacing) == 1;
    }
    int Race(const Board &b) {
        const uint16_t step = Word(b, kStep);
        if (Started(b) && step < 0xC0) {
            for (size_t i = 0; i < 8; i++) {
                if (step < kPrograms[i + 1]) {
                    return step - kPrograms[i];
                }
            }
        }
        return -1;
    }

    // Start at race: the program picked starts further on
    bool ProgramPicked(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kRaces && Race(b) == 0) {
            SetWord(b, kStep, static_cast<uint16_t>(Word(b, kStep) + want));
        }
        return false;
    }

    // Never tired: a person's horse keeps the strength it started with
    void NeverTired(Board &b) {
        for (uint32_t i = 0; i < kHorses && Playing(b); i++) {
            const uint32_t horse = kHorse + i * kHorseSize;
            const uint8_t whose = Byte(b, horse + kWhose);
            if ((whose == 1 || whose == 2) && Byte(b, horse + kDone) == 0 && Word(b, horse + kStrength) < kFull) {
                SetWord(b, horse + kStrength, kFull);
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
                AddHook(kProgramPc, "program picked", ProgramPicked);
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4FA9, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
