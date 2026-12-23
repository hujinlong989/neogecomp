// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Puzzled (1990, SNK; Joy Joy Kid): its facts for the one-screen games' toolkit (runtime/sports.h). One player or two climb
// a tower each, six stages of ten floors, neither in the other's way: no match, so Start at floor and an aid.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of a scripted game):
//   0x100600, 0x100910 : player 1's and player 2's blocks
//     +0x40 (u16) how fast the blocks fall (from 0040, 0700 the most), +0x42 (u16) frames on this floor, by which they
//                 speed up (0x002D60)
//     +0x306 (u8) the floor, from 0 (after the 60th they come again, harder), +0x307 its stage, +0x308 its place in the
//                 stage (0x002614)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetByte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kBlocks[] = {0x100600, 0x100910};
    constexpr uint32_t kSpeed = 0x40, kFrames = 0x42, kFloor = 0x306, kStage = 0x307, kInStage = 0x308;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kTowerPc = 0x001C84; // the tower is shown, before a stage's first floor
    constexpr uint16_t kSlowest = 0x40;
    constexpr int kFloors = 60, kFloorsAStage = 10;

    bool Started(const Board &b, int side) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && Byte(b, kBiosPlayers + static_cast<uint32_t>(side)) == 1;
    }
    int CurrentFloor(const Board &b) {
        for (int side = 0; side < 2; side++) {
            if (Started(b, side)) {
                return Byte(b, kBlocks[side] + kFloor) % kFloors;
            }
        }
        return -1;
    }

    // Start at floor: a game's first floor becomes the one chosen
    bool Tower(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        const uint32_t block = c.a[6] & 0xFFFFFF;
        const int side = block == kBlocks[1] ? 1 : 0;
        if (want > 0 && want < kFloors && block == kBlocks[side] && Started(b, side) && Byte(b, block + kFloor) == 0) {
            SetByte(b, block + kFloor, static_cast<uint8_t>(want));
            SetByte(b, block + kStage, static_cast<uint8_t>(want / kFloorsAStage));
            SetByte(b, block + kInStage, static_cast<uint8_t>(want % kFloorsAStage));
        }
        return false;
    }

    // Take your time: the blocks fall as slowly as they can, and never hurry
    void NoHurry(Board &b) {
        for (int side = 0; side < 2; side++) {
            if (Started(b, side) && Word(b, kBlocks[side] + kFrames) > 1) {
                SetWord(b, kBlocks[side] + kFrames, 1);
                SetWord(b, kBlocks[side] + kSpeed, kSlowest);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 0; i < kFloors; i++) {
            f.stages.push_back("Stage " + std::to_string(1 + i / kFloorsAStage) + ", floor " + std::to_string(1 + i % kFloorsAStage));
        }
        f.stageLabel = "Start at floor";
        f.stageHelp = "A new game starts at the floor chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kTowerPc, "tower shown", Tower);
            }
        };
        f.stage = CurrentFloor;
        f.aids = {{"no_hurry", "Take your time", "The blocks fall as slowly as they can, and never speed up.", NoHurry}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xC1EC, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
