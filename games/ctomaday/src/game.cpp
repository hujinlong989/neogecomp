// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Captain Tomaday (1999, Visco): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (found from RAM logs and the game's 68000 code):
//   0x1012C2, C3 (u8)   : what each side is at (3 = playing, 4 = asking to go on)
//   0x1012D6 (u16)      : what the game is at (6 = a game is set up, at 013846; 7 = it is played)
//   0x1012DE (u16)      : 1 = begin at the stage in 0x1012F6 and the area in 0x1012F8 (read at 013846 and 013AD0: the
//                         developers' own stage select, which nothing in the game reaches)
//   0x101378, 94        : each side's record: +4 (s16) tomatoes left (taken at 0035BC), +0xA (u32) score
//   0x10403C, 3E (u16)  : the stage (0 to 4) and the area in it (0 to 3; the last is the boss's)
//   0x104048, 4C, 50    : the steps of a game, a stage and an area (3, 9 and from 2 up: an area being played)
//   0x10405E, B2        : each side's group of tomatoes: +0x4E (u16) cannot be hurt (tested at 015B90), +0x50 (s32) for so long
//   0x104106            : 2 tomatoes, 0x1F0 apart, each with 4 fists from +0x72, 0x56 apart; 0x1044F2: 64 others, 0x9E apart.
//                         All begin alike: +2, +6 (s16) where it is; +0x16 (u16) its kind (3 an enemy, 4 its shot, 5 a can,
//                         6 a thing to pick up); +0x18 and +0x1E (u16) it is tested;
//                         +0x20, 22, 24, 26 (s16) its box (left, top, width, height); +0x28 (u16) the slot is in use
//   0x10FDB6, B7 (u8)   : the BIOS's: 1 = a person plays that side
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using shmup::Byte;
    using shmup::SetByte;
    using shmup::SetWord;
    using shmup::SWord;
    using shmup::Word;

    constexpr uint32_t kSides = 0x1012C2, kGameStep = 0x1012D6, kBeginAt = 0x1012DE, kBeginStage = 0x1012F6, kBeginArea = 0x1012F8;
    constexpr uint32_t kRecords[] = {0x101378, 0x101394}, kGroups[] = {0x10405E, 0x1040B2};
    constexpr uint32_t kStage = 0x10403C, kArea = 0x10403E, kStages = 0x104048, kAreaStep = 0x10404C;
    constexpr uint32_t kTomatoes = 0x104106, kOthers = 0x1044F2, kPlayers = 0x10FDB6;
    constexpr int kStageCount = 5, kAreas = 4;
    // A game's first stage is about to be set up
    constexpr uint32_t kSetUpPc = 0x013846;

    bool Playing(const Board &b, int side) {
        return Byte(b, kSides + static_cast<uint32_t>(side)) == 3;
    }

    bool InStage(const Board &b) {
        return b.l.cartVectors && b.frame >= 400 && Word(b, kGameStep) == 7 && Word(b, kStages) == 3 && Word(b, kAreaStep) == 9 &&
               (Playing(b, 0) || Playing(b, 1));
    }

    int CurrentStage(const Board &b) {
        return InStage(b) && Word(b, kStage) < kStageCount ? Word(b, kStage) : -1;
    }

    bool BossOn(const Board &b) {
        return InStage(b) && Word(b, kArea) == kAreas - 1;
    }

    bool SetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = shmup::TargetStage(b);
        if (want >= 0 && want < kStageCount && Word(b, kBeginAt) != 1) {
            SetWord(b, kBeginStage, static_cast<uint16_t>(want));
            SetWord(b, kBeginArea, shmup::ToBoss(b) ? kAreas - 1 : 0);
            SetWord(b, kBeginAt, 1);
        }
        return false;
    }

    void Invincible(Board &b, bool on) {
        if (!InStage(b)) {
            return;
        }
        for (const uint32_t group : kGroups) {
            if (on) {
                // (the game counts the time down, and takes the mark off when it is over)
                SetWord(b, group + 0x4E, 1);
                SetWord(b, group + 0x50, 0);
                SetWord(b, group + 0x52, 2);
            }
        }
    }

    void InfiniteTomatoes(Board &b) {
        for (int side = 0; side < 2; side++) {
            if (InStage(b) && Playing(b, side) && SWord(b, kRecords[side] + 4) < 2) {
                SetWord(b, kRecords[side] + 4, 2);
            }
        }
    }

    void Box(const Board &b, uint32_t thing, HitBox::Kind kind, std::vector<HitBox> &out) {
        if (Word(b, thing + 0x28) == 0 || Word(b, thing + 0x18) == 0 || Word(b, thing + 0x1E) == 0) {
            return;
        }
        const float x = static_cast<float>(SWord(b, thing + 2) + SWord(b, thing + 0x20));
        const float y = static_cast<float>(SWord(b, thing + 6) + SWord(b, thing + 0x22) - 16);
        const float x1 = x + static_cast<float>(SWord(b, thing + 0x24)), y1 = y + static_cast<float>(SWord(b, thing + 0x26));
        if (x1 > x && y1 > y && x1 > 0 && x < 320 && y1 > 0 && y < 224) {
            out.push_back({x, y, x1, y1, kind, 2});
        }
    }

    // Each box the game's test (014A24, its one test) takes from what is in the slots, as it chooses them at 018F26
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        for (uint32_t i = 0; i < 64; i++) {
            const uint32_t thing = kOthers + 0x9E * i;
            const uint16_t state = Word(b, thing + 0x2A);
            if (state == 3 || state == 7) {
                const uint16_t kind = Word(b, thing + 0x16);
                Box(b, thing, kind == 6 ? HitBox::Pickup : kind == 4 ? HitBox::Bullet : HitBox::Body, out);
            }
        }
        for (uint32_t i = 0; i < 2; i++) {
            const uint32_t tomato = kTomatoes + 0x1F0 * i;
            const uint16_t state = Word(b, tomato + 0x36);
            if (Word(b, tomato + 0x28) == 0 || (state != 1 && state != 3 && state != 7 && state != 9)) {
                continue;
            }
            for (uint32_t fist = 0; fist < 4; fist++) {
                const uint32_t at = tomato + 0x72 + 0x56 * fist;
                if (Word(b, at + 0x30) == 3) {
                    Box(b, at, HitBox::Shot, out);
                }
            }
            Box(b, tomato, HitBox::Ship, out);
        }
    }

    int UnseenTo(Board &b, int /*stage*/, bool toBoss) {
        if (b.frame >= 6000 || (InStage(b) && (!toBoss || BossOn(b)))) {
            return -1;
        }
        if (b.frame < 400) {
            return 0;
        }
        const uint64_t t = (b.frame - 400) % 40;
        if (Byte(b, kPlayers) == 0) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0;
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kSetUpPc, "set up", SetUp);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteShips = InfiniteTomatoes;
        f.shipsLabel = "Infinite tomatoes";
        f.shipsHelp = "The tomatoes in reserve never run out.";
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Bullet | 1u << HitBox::Body | 1u << HitBox::Shot | 1u << HitBox::Pickup;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        // (SNK's sound driver: its command-type table in M1, type 2 the music; 20 stops it, 0A fades it)
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x63E5, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
