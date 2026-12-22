// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Alpha Mission II (1991, SNK): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x101000, 0x101100   : player 1's and player 2's ship. In it and in every object: +00, +04 (u16, then a fraction) its place in
//     the area, the height counted up; +14 (u16) what it is doing (the ship: 0 coming in, 1 flying, 2 starting, 3 down);
//     +17 (u8) its kind, 0 = free, negative = over; +2C (u8) the kind of what has just hit it; +32, +2E (s16) its box from
//     and to, across; +30, +34 (s16) from and to, down; +54 (u8) bit 7 = can be hit; the ship's alone: +64 (u8) the armor it
//     wears; +83 (u8) not 0 = it wears one; +A0, +A1 (u8) the power of its laser and its missiles, 3 at first and 0 the
//     most; +DC (s16) the armor's energy, up to 0x18; +F2 (u8) ships left after this one; +F3 (u8) bit 7 = playing
//   0x102A00, 0x103180   : player 1's and player 2's shots, 15 of 0x80 bytes each; 0x103B00, 0x104500 their missiles and
//     armors' shots, 20 each
//   0x105700             : what flies, 30; 0x106600 what is on the ground, 70 (kind 5: an item); 0x108900 the enemies' bullets, 20
//   0x100032 (u16)       : the scene a new game (3) or a continued one begins at; 0x100190 (u16) the area, 0 to 7, and 8
//     to 15 the second time round; 0x100198 (u16) the scene
//   0x10004F (u8)        : not 0 = the demo; 0x100003 (u8) bit 0 = the ships are moved
//   0x101200, 0x101210   : the area's place on the screen, across and up
//   0x1001F0 (u16)       : how far into the area; 0x100F3C (u8) bit 7 = flying on at nine times the speed (the item that does so:
//     00A614), to 0x100F40 (u16), after which the area's two speeds are again what 0x100F3D and 3F have kept;
//     0x100F38 (u8) the top three bits = the area waits (for an enemy to be beaten)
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

    constexpr uint32_t kShips[2] = {0x101000, 0x101100};
    constexpr uint32_t kDoing = 0x14, kKind = 0x17, kFrom = 0x32, kTop = 0x30, kTo = 0x2E, kBottom = 0x34, kCanHit = 0x54;
    constexpr uint32_t kArmored = 0x83, kLaser = 0xA0, kMissile = 0xA1, kEnergy = 0xDC, kShipsLeft = 0xF2, kIn = 0xF3;
    constexpr uint32_t kObjectSize = 0x80, kFlying = 0x105700, kGround = 0x106600, kBullets = 0x108900;
    constexpr uint32_t kShots[2][2] = {{0x102A00, 0x103180}, {0x103B00, 0x104500}};
    constexpr uint32_t kBeginAt = 0x100032, kArea = 0x100190, kScene = 0x100198, kDemo = 0x10004F, kShipsMove = 0x100003;
    constexpr uint32_t kViewX = 0x101200, kViewY = 0x101210;
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint64_t kBooted = 300;
    constexpr int kAreas = 8;
    constexpr uint16_t kNewGame = 3;
    // The scene each area begins with (the program's own list of them, 0037EA)
    constexpr uint16_t kAreaScene[kAreas] = {3, 0x0B, 0x11, 0x1B, 0x23, 0x2B, 0x33, 0x37};
    // The scenes that are an area being flown (the first time round, then the second)
    constexpr uint8_t kFlown[] = {0x04, 0x0E, 0x14, 0x1E, 0x26, 0x2E, 0x36, 0x3A, 0x42, 0x4C, 0x52, 0x5C, 0x64, 0x6C, 0x74, 0x78};

    constexpr uint32_t kFar = 0x1001F0, kRush = 0x100F3C, kRushTo = 0x100F40, kUnhurt = 0x100196, kStops = 0x100F38;
    constexpr uint32_t kSpeeds[2] = {0x10121E, 0x101E1E}, kSpeedsKept[2] = {0x100F3F, 0x100F3D};
    constexpr uint16_t kRushFrom = 0x0180;
    // How far into each area its boss comes: where the program's list of the areas' music (008C58) has its boss's; area 2 is one
    // great ship, from 0x0600 on, and area 5's boss is where its list of speeds (0493C6) stops
    constexpr uint16_t kBossAt[kAreas] = {0x1100, 0x0600, 0x0F98, 0x12DF, 0x1800, 0x12D8, 0x14D0, 0x0200};

    constexpr uint32_t kScrollPc = 0x008034;                             // the area is about to go on
    constexpr uint32_t kBeginPc = 0x019C68;                              // the scene a game begins at is about to be read
    constexpr uint32_t kFlyingHitPc = 0x008F3C, kFlyingHitDonePc = 0x008F90; // the ship in a5 against what flies
    constexpr uint32_t kBulletHitPc = 0x0090C4, kBulletHitDonePc = 0x009114; // and against the bullets

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && Byte(b, kDemo) == 0;
    }
    bool InStage(const Board &b) {
        if (!InGame(b)) {
            return false;
        }
        for (const uint8_t scene : kFlown) {
            if (Word(b, kScene) == scene) {
                return true;
            }
        }
        return false;
    }
    bool Playing(const Board &b, int side) {
        return InStage(b) && Byte(b, kShips[side] + kKind) != 0 && Byte(b, kShips[side] + kIn) != 0;
    }
    int Stage(const Board &b) {
        return InStage(b) ? Word(b, kArea) % kAreas : -1;
    }

    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int area = shmup::TargetStage(b);
        if (area > 0 && area < kAreas && Word(b, kBeginAt) == kNewGame) {
            SetWord(b, kBeginAt, kAreaScene[area]);
            SetByte(b, kShipsMove, Byte(b, kShipsMove) | 1); // (as a continued game has it: 004404)
        }
        return false;
    }
    bool FlyingHit(M68K &c) {
        if (!shmup::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        c.pc = kFlyingHitDonePc;
        return true;
    }
    bool BulletHit(M68K &c) {
        if (!shmup::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        c.pc = kBulletHitDonePc;
        return true;
    }

    bool BossOn(const Board &b) {
        const int area = Stage(b);
        return area >= 0 && Word(b, kFar) >= kBossAt[area] && Byte(b, kRush) == 0;
    }
    // Straight to the boss: the item that flies on fast, but all the way there, whatever speeds and stops the area's own list
    // has on the way
    bool Scroll(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int area = Stage(b);
        if (!shmup::ToBoss(b) || area < 0) {
            return false;
        }
        const uint16_t to = static_cast<uint16_t>((kBossAt[area] - 0x40) & 0xFF00), far = Word(b, kFar);
        if (far < kRushFrom || far >= to) {
            return false;
        }
        const bool begins = Byte(b, kRush) == 0;
        for (int n = 0; n < 2; n++) {
            const uint8_t speed = Byte(b, kSpeeds[n]);
            if (begins || speed != static_cast<uint8_t>(Byte(b, kSpeedsKept[n]) * 9)) {
                SetByte(b, kSpeedsKept[n], speed);
                SetByte(b, kSpeeds[n], static_cast<uint8_t>(speed * 9));
            }
        }
        SetByte(b, kRush, 0x80);
        SetByte(b, kStops, Byte(b, kStops) & 0x1F);
        SetWord(b, kRushTo, to);
        SetWord(b, kUnhurt, 0x7FFF);
        return false;
    }

    template <typename F> void EachShip(Board &b, F f) {
        for (int side = 0; side < 2; side++) {
            if (Playing(b, side)) {
                f(kShips[side]);
            }
        }
    }
    void InfiniteShips(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            if (Byte(b, ship + kShipsLeft) < 2) {
                SetByte(b, ship + kShipsLeft, 2);
            }
        });
    }
    // (the armors' attacks take it, and hits; it is left as it is while the ship wears none)
    void InfiniteEnergy(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            if (Byte(b, ship + kArmored) != 0 && SWord(b, ship + kEnergy) > 0) {
                SetWord(b, ship + kEnergy, 0x18);
            }
        });
    }
    void MaxPower(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            SetByte(b, ship + kLaser, 0);
            SetByte(b, ship + kMissile, 0);
        });
    }

    void Add(const Board &b, std::vector<HitBox> &out, uint32_t object, HitBox::Kind kind) {
        const uint8_t is = Byte(b, object + kKind);
        if (is == 0 || is >= 0x80 || Byte(b, object + kCanHit) < 0x80) {
            return;
        }
        const int x = static_cast<int16_t>(Word(b, object) + Word(b, kViewX));
        const int y = static_cast<int16_t>(Word(b, kViewY) + 0x1F0 - Word(b, object + 4));
        const int from = x + SWord(b, object + kFrom), to = x + SWord(b, object + kTo);
        const int top = y + SWord(b, object + kTop), bottom = y + SWord(b, object + kBottom);
        if (from >= to || top >= bottom || to <= 0 || from >= 320 || bottom <= 0 || top >= 224) {
            return;
        }
        out.push_back({static_cast<float>(from), static_cast<float>(top), static_cast<float>(to), static_cast<float>(bottom), kind, 2});
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        for (uint32_t n = 0; n < 70; n++) {
            const uint32_t object = kGround + n * kObjectSize;
            Add(b, out, object, Byte(b, object + kKind) == 5 ? HitBox::Pickup : HitBox::Ground);
        }
        for (uint32_t n = 0; n < 30; n++) {
            Add(b, out, kFlying + n * kObjectSize, HitBox::Body);
        }
        for (uint32_t n = 0; n < 20; n++) {
            Add(b, out, kBullets + n * kObjectSize, HitBox::Bullet);
        }
        for (int side = 0; side < 2; side++) {
            for (uint32_t n = 0; n < 15; n++) {
                Add(b, out, kShots[0][side] + n * kObjectSize, HitBox::Shot);
            }
            for (uint32_t n = 0; n < 20; n++) {
                Add(b, out, kShots[1][side] + n * kObjectSize, HitBox::Shot);
            }
            if (Playing(b, side) && (Word(b, kShips[side] + kDoing) & 0x7FFF) <= 1) {
                Add(b, out, kShips[side], HitBox::Ship);
            }
        }
    }

    // A coin, Start, then A through How to play
    int UnseenTo(Board &b, int stage, bool) {
        if (b.frame >= 5000u || Stage(b) == stage) {
            return -1;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        return t < 4 ? kUnseenCoin : t >= 10 && t < 14 ? kUnseenStart : t >= 20 && t < 24 ? static_cast<int>(kInButton1) : 0;
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Area 1", "Area 2", "Area 3", "Area 4", "Area 5", "Area 6", "Area 7", "Area 8"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "a game begins", Begin);
                AddHook(kScrollPc, "an area goes on", Scroll);
                AddHook(kFlyingHitPc, "ship against what flies", FlyingHit);
                AddHook(kBulletHitPc, "ship against bullets", BulletHit);
            }
        };
        f.stage = Stage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &, bool) {}; // (the hooks of the hits do it)
        f.infiniteShips = InfiniteShips;
        f.infiniteBombs = InfiniteEnergy;
        f.bombsLabel = "Infinite armor energy";
        f.bombsHelp = "An armor worn stays at full energy, its attacks and hits included.";
        f.maxPower = MaxPower;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Pickup) | (1u << HitBox::Ground);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x54D4, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
