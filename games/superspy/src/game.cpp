// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Super Spy (1990, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x101018 (u8)        : not 0 while How to play is shown before the game
//   0x1015B2 (u16)       : which building (0, its floors 1F, 2F, 3F and B1; 1, of 16), 0x1015BE (u16) which floor of it, from 0
//   0x1015B8, 0x1015BC   : the place on the floor: across and which corridor, 320 for each step of its map (06B000)
//   0x10181E (u16)       : health; 0x10181C how much is full (more at each level)
//   0x10189C (u32)       : the score, BCD
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetByte;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kHowTo = 0x101018, kBuilding = 0x1015B2, kX = 0x1015B8, kCorridor = 0x1015BC, kFloor = 0x1015BE;
    constexpr uint32_t kHealth = 0x10181E, kHealthFull = 0x10181C, kScore = 0x10189C;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr uint16_t kStep = 320;
    constexpr int kFirstFloors = 4, kFloors = 20;
    // Where each floor is come to from the one before (the stairs' and lifts' table, 00875E): along the corridor, and which
    constexpr uint8_t kArrives[kFloors][2] = {{0, 0}, {5, 0}, {5, 0}, {0, 0},                                                 //
                                              {0, 0}, {5, 0}, {4, 0}, {5, 0}, {5, 0}, {5, 0}, {4, 0}, {0, 0},                 //
                                              {5, 0}, {0, 0}, {0, 0}, {5, 0}, {5, 0}, {5, 0}, {4, 0}, {0, 0}};

    constexpr uint32_t kBeginPc = 0x000F1C; // a new game's first floor is set

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const int stage = (Word(b, kBuilding) ? kFirstFloors : 0) + Word(b, kFloor);
        return InGame(b) && Byte(b, kHowTo) == 0 && stage < kFloors ? stage : -1;
    }

    // A new game's first floor: the one chosen, where the way up to it ends
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (InGame(b) && stage > 0 && stage < kFloors) {
            const bool second = stage >= kFirstFloors;
            SetWord(b, kBuilding, second);
            SetWord(b, kFloor, static_cast<uint16_t>(second ? stage - kFirstFloors : stage));
            SetWord(b, kX, static_cast<uint16_t>(kArrives[stage][0] * kStep));
            SetWord(b, kCorridor, static_cast<uint16_t>(kArrives[stage][1] * kStep));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        if (CurrentStage(b) >= 0 && Word(b, kHealth) != 0 && Word(b, kHealth) < Word(b, kHealthFull)) {
            SetWord(b, kHealth, Word(b, kHealthFull));
        }
    }

    // A coin, Start, and A through the opening; score attack is player 1's from Start
    int UnseenTo(Board &b, int stage) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : CurrentStage(b) >= 0)) {
            return -1;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        if (!InGame(b)) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t % 20 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    beat::Facts Facts() {
        beat::Facts f;
        for (int i = 0; i < kFloors; i++) {
            const bool second = i >= kFirstFloors;
            f.stages.push_back(std::string(second ? "Second" : "First") + " building, " +
                               (i == kFirstFloors - 1 ? "basement" : "floor " + std::to_string((second ? i - kFirstFloors : i) + 1)));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "begin game", Begin);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore)) : 0; };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xC766, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
