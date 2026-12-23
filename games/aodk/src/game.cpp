// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aggressors of Dark Kombat: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
// Work RAM base (a6) is 108000. The ring is deep: places are three words, across, up and into the picture, in 1/64 pixel
// (a depth of two shows as one line). The two fighters are the objects at 100000 and 100100, what they throw (and the ring's
// weapons in the air) the eight from 100600, 100 bytes each:
//   +28              nonzero while the object is there
//   +50              its attack's number (the table at 048EFA, 10 bytes each: its first word is its box in the one at 04EEFA)
//   +56              nonzero while its attack is out; +5D while nothing can hit it
//   +5C              nonzero while it can act
//   +66              its life, a word (0BFF full)
//   +72              its Crazy gauge, a word: past FFFF it is full, and +70's bit 0 is set (03A338)
//   +80              what it is doing, a word: 0008 to 000E guarding, 02xx attacking or jumping, 03xx hit, down or held
//   +A6              1 facing left
//   +AA              whose it is (1, 2)
//   +B4, +B6, +B8    its place: across, up, into the picture
//   +D0              its boxes that can be hit (the table at 0552FA, 40 bytes each: three boxes of 10; 039884)
//   +D6              its box that pushes (the table at 06E0FA, 10 bytes each; 0366AC)
// A box is six words from the object's place: ahead of it and how wide, up and how high, into the picture and how deep.
//   10B004           1 while a round is fought
//   10B080, 10B0C0   a block a side: +00 1 a person's; +0A 1 once its fighter is chosen
//   10B649           the round's clock (120 to 0)
//   10C043           the rounds before this one
//   10CE02, 10CE04, 10CE06   the camera's place, in pixels: across, up, into the picture
#include "../../../runtime/fight.h"
#include "../../../runtime/adk_wide.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x100000, kProjectiles = 0x100600, kSpace = 0x100, kProjectileCount = 8;
    constexpr uint32_t kInRound = 0x10B004, kSides = 0x10B080, kSideSpace = 0x40, kSideChosen = 0x0A;
    constexpr uint32_t kClock = 0x10B649, kRoundsBefore = 0x10C043, kCamera = 0x10CE02;
    constexpr uint32_t kUserMode = 0x10FDAF;
    // In an object
    constexpr uint32_t kThere = 0x28, kAttack = 0x50, kAttacking = 0x56, kCanAct = 0x5C, kSafe = 0x5D, kLife = 0x66, kGaugeFull = 0x70, kGauge = 0x72, kDoing = 0x80,
                       kFacing = 0xA6, kSide = 0xAA, kX = 0xB4, kY = 0xB6, kZ = 0xB8, kHurt = 0xD0, kPush = 0xD6;
    // The program's tables
    constexpr uint32_t kAttacks = 0x048EFA, kAttackBoxes = 0x04EEFA, kHurtBoxes = 0x0552FA, kPushBoxes = 0x06E0FA;
    constexpr int kLifeFull = 0x0BFF, kClockHeld = 119;
    // (the picture's middle, and the line the ring's nearest place is on)
    constexpr float kMiddle = 160, kFloor = 200;

    uint32_t At(int player) {
        return kFighters + kSpace * static_cast<uint32_t>(player);
    }
    int RomWord(const Board &b, uint32_t address) {
        return address + 1 < b.program.size() ? static_cast<int16_t>(b.program[address] << 8 | b.program[address + 1]) : 0;
    }
    uint32_t Number(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF);
    }

    float ScreenX(const Board &b, uint32_t at) {
        return static_cast<float>(fight::Word(b, at + kX)) / 64.0f - static_cast<float>(fight::Word(b, kCamera)) + kMiddle;
    }
    float ScreenY(const Board &b, uint32_t at) {
        return kFloor + static_cast<float>(fight::Word(b, kCamera + 2) + fight::Word(b, kCamera + 4)) -
               static_cast<float>(fight::Word(b, at + kY)) / 64.0f - static_cast<float>(fight::Word(b, at + kZ)) / 128.0f;
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && fight::Byte(b, kInRound) == 1 && fight::Byte(b, At(0) + kThere) &&
               fight::Byte(b, At(1) + kThere) && fight::GameRunning(b, At(0));
    }

    // (a box with no height is none: 039A88)
    void Add(std::vector<HitBox> &out, const Board &b, uint32_t at, HitBox::Kind kind, int owner, uint32_t box) {
        const float width = static_cast<float>(RomWord(b, box + 2)) / 64.0f, height = static_cast<float>(RomWord(b, box + 6)) / 64.0f;
        if (width == 0 || height == 0) {
            return;
        }
        const float ahead = static_cast<float>(RomWord(b, box)) / 64.0f, up = static_cast<float>(RomWord(b, box + 4)) / 64.0f;
        const float x = ScreenX(b, at), y = ScreenY(b, at);
        const float left = fight::Byte(b, at + kFacing) ? x - ahead - width : x + ahead;
        HitBox found{left, y - up - height, left + width, y - up, kind};
        found.owner = static_cast<uint8_t>(owner);
        out.push_back(found);
    }
    void AddAttack(std::vector<HitBox> &out, const Board &b, uint32_t at, HitBox::Kind kind, int owner) {
        if (fight::Byte(b, at + kAttacking)) {
            Add(out, b, at, kind, owner, kAttackBoxes + 16 * static_cast<uint32_t>(RomWord(b, kAttacks + 16 * Number(b, at + kAttack)) & 0xFFFF));
        }
    }

    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            const uint32_t at = At(p);
            if (!fight::Byte(b, at + kThere)) {
                continue;
            }
            if (!fight::Byte(b, at + kSafe) && Number(b, at + kHurt)) {
                for (uint32_t n = 0; n < 3; n++) {
                    Add(out, b, at, HitBox::Hurt, p, kHurtBoxes + 64 * Number(b, at + kHurt) + 16 * n);
                }
            }
            if (Number(b, at + kPush)) {
                Add(out, b, at, HitBox::Push, p, kPushBoxes + 16 * Number(b, at + kPush));
            }
            AddAttack(out, b, at, HitBox::Attack, p);
        }
        for (uint32_t n = 0; n < kProjectileCount; n++) {
            const uint32_t at = kProjectiles + kSpace * n;
            if (fight::Byte(b, at + kThere)) {
                AddAttack(out, b, at, HitBox::ShotAttack, fight::Byte(b, at + kSide) == 2 ? 1 : 0);
            }
        }
    }

    fight::Facts Facts() {
        fight::Facts f;
        f.fighting = Fighting;
        // (player 1's How to play runs first; player 2 is let in at the character select after it)
        f.selectAfterJoin = 60;
        f.chosen = [](const Board &b, int p) { return fight::Byte(b, kSides + kSideSpace * static_cast<uint32_t>(p) + kSideChosen) != 0; };
        f.round = [](const Board &b) { return fight::Byte(b, kRoundsBefore) + 1; };
        f.screenX = [](const Board &b, int p) { return static_cast<int>(ScreenX(b, At(p))); };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, At(p) + kY) > 0; };
        f.facingRight = [](const Board &b, int p) { return !fight::Byte(b, At(p) + kFacing); };
        f.life = [](const Board &b, int p) {
            const int life = fight::Word(b, At(p) + kLife);
            return life > kLifeFull || life < 0 ? 0 : life;
        };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, At(p) + kLife, static_cast<uint16_t>(life)); };
        f.lifeFull = kLifeFull;
        // (the gauge at its end, as the hit that fills it leaves it)
        f.fillPower = [](Board &b, int p) {
            fight::SetWord(b, At(p) + kGauge, 0xFFFF);
            fight::SetByte(b, At(p) + kGaugeFull, fight::Byte(b, At(p) + kGaugeFull) | 1);
        };
        f.clockValue = [](const Board &b) { return static_cast<int>(fight::Byte(b, kClock)); };
        f.holdClock = [](Board &b) { fight::SetByte(b, kClock, kClockHeld); };
        f.act = [](const Board &b, int p) {
            const int doing = fight::Word(b, At(p) + kDoing) & 0xFFFF;
            if (fight::Byte(b, At(p) + kCanAct)) {
                return fight::Act::Free;
            }
            return doing >= 0x300 ? fight::Act::Hit : doing >= 0x08 && doing <= 0x0E ? fight::Act::Guard : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) { fight::SetByte(b, kSides + kSideSpace * static_cast<uint32_t>(p), 1); };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotAttack;
        // (where the game tests its attacks)
        f.strip.fixedFrom = 350; // (the life bars)
        f.stageAtPicture = true;
        f.stageColumns = fight::AdkStage<0x108216, -160, 160>;
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                // A fighter's X, 64 to a pixel, stopped D1 from the camera's (in D5)
                AddHook(0x036CDE, "wide walls", [](M68K &c) {
                    const auto &b = static_cast<Board &>(c.bus);
                    if (fight::WideArena(b)) {
                        const bool right = static_cast<int16_t>(c.d[4]) >= static_cast<int16_t>(c.d[5]);
                        c.d[1] += static_cast<uint32_t>(fight::AdkRoom<0x10CE02, -160, 160>(b, right) * 64);
                    }
                    return false;
                });
                AddHook(0x0393E2, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Adk, 0x6A82, 0, 0, 0, 0xFF, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
