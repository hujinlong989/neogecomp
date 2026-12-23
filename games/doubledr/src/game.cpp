// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Double Dragon: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
//   10042A, 10052A   the fighters, and from 10062A nineteen more objects (what is thrown, sparks), 100 bytes each:
//     +00            bit 0 it takes part in the hits (an object), bit 1 the round's last blow has landed, bit 6 player 2's
//     +01            bit 2: off the ground, or at the stage's edge; bit 4: off the ground; bit 5: facing left; bit 6: hits nothing
//     +06, +0A       across the stage and down it (words; 1E8 is the ground)
//     +1C            what it is doing (a word): to 2D free, 2E to 31 a guard, 32 to 57 hit, down or getting up
//     +1F            bit 3: an attack; bit 6: its attack has hit
//     +25            1 the computer plays it
//     +26            the damage it has taken (a word, 6800 all it can)
//     +2C            its picture's number (0 none)
//     +E6            its charge gauge (a word, 6800 full)
//   102242           the round's clock (BCD, 99 down; FF once the round is over)
//   102268           rounds fought before this one in the match (a word)
//   10226A           the routine the game runs each frame: 11310 Round 1, 11344 the fight, from 1140C its end
//   105AC8           the zoom (a word: 100 less this is the scale's 1/256ths)
//   105AD6           the stage's place at the middle of the picture; 105AEA, 105AEC how far up the picture is moved
//   1003CA, 1003CC   1 once player 1 and player 2 has chosen
// A picture's boxes (2E0002, a word each to its list) are ten bytes each: 00 another follows, 01 bit 6 where it can be
// hit, bit 7 its attack, then the middle across, the middle down, half the width and half the height. The first also
// pushes.
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x10042A, kThrown = 0x10062A, kObjectSize = 0x100, kThrownCount = 19;
    constexpr uint32_t kClock = 0x102242, kRoundsBefore = 0x102268, kRoutine = 0x10226A, kChosen = 0x1003CA;
    constexpr uint32_t kZoom = 0x105AC8, kCamera = 0x105AD6, kUp = 0x105AEA, kUpToo = 0x105AEC;
    constexpr uint32_t kPlayerIn = 0x10FDB6, kUserMode = 0x10FDAF;
    // In an object's block
    constexpr uint32_t kFlags = 0x00, kState = 0x01, kX = 0x06, kY = 0x0A, kDoing = 0x1C, kAttacks = 0x1F, kComputer = 0x25, kDamage = 0x26, kPicture = 0x2C, kCharge = 0xE6;
    // The program's tables and routines
    constexpr uint32_t kBoxLists = 0x2E0002, kBoxTest = 0x025576;
    constexpr uint32_t kRoundCall = 0x011310, kRoundOver = 0x011420;
    constexpr int kLifeFull = 0x6800, kGround = 0x1E8, kGroundOnScreen = 216, kMiddle = 160;

    uint32_t At(int player) {
        return kFighters + kObjectSize * static_cast<uint32_t>(player);
    }
    // The program, its second MB too
    uint8_t Rom(const Board &b, uint32_t address) {
        const size_t at = address >= 0x200000 && address < 0x300000 ? b.l.bankBase + (address & 0xFFFFF) : address;
        return at < b.program.size() ? b.program[at] : 0;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }

    bool Fighting(const Board &b) {
        const uint32_t routine = static_cast<uint32_t>(fight::Word(b, kRoutine) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, kRoutine + 2) & 0xFFFF);
        return fight::Byte(b, kUserMode) == 2 && routine >= kRoundCall && routine < kRoundOver && fight::GameRunning(b, At(0));
    }

    int ScreenX(const Board &b, uint32_t at) {
        return fight::Word(b, at + kX) - fight::Word(b, kCamera) + kMiddle;
    }
    float GroundY(const Board &b) {
        return static_cast<float>(kGroundOnScreen - fight::Word(b, kUp) - fight::Word(b, kUpToo));
    }

    void Add(std::vector<HitBox> &out, const Board &b, uint32_t at, uint32_t box, HitBox::Kind kind, int owner) {
        const int across = RomWord(b, box + 2), halfWide = RomWord(b, box + 6), halfHigh = RomWord(b, box + 8);
        const float x = static_cast<float>(ScreenX(b, at) + (fight::Byte(b, at + kState) & 0x20 ? across : -across));
        const float y = GroundY(b) + static_cast<float>(fight::Word(b, at + kY) - kGround + RomWord(b, box + 4));
        const float w = static_cast<float>(halfWide), h = static_cast<float>(halfHigh);
        HitBox found{x - w, y - h, x + w, y + h, kind};
        found.owner = static_cast<uint8_t>(owner);
        out.push_back(found);
    }
    // (as 25800 tests them: an attack that has hit is not tested again)
    void AddAll(std::vector<HitBox> &out, const Board &b, uint32_t at, int owner, bool thrown) {
        const int picture = fight::Word(b, at + kPicture) & 0xFFFF;
        if (!picture) {
            return;
        }
        const bool hitsNothing = fight::Byte(b, at + kState) & 0x40;
        const bool attacks = (fight::Byte(b, at + kAttacks) & 0x48) == 0x08 && !hitsNothing;
        uint32_t box = kBoxLists + 2 * static_cast<uint32_t>(RomWord(b, kBoxLists + 2 * static_cast<uint32_t>(picture)) & 0xFFFF);
        for (int n = 0; n < 8; n++, box += 10) {
            const uint8_t is = Rom(b, box + 1);
            if (!thrown && n == 0) {
                Add(out, b, at, box, HitBox::Push, owner);
            }
            if (!thrown && is & 0x40 && !hitsNothing) {
                Add(out, b, at, box, HitBox::Hurt, owner);
            }
            if (is & 0x80 && attacks) {
                Add(out, b, at, box, thrown ? HitBox::ShotAttack : HitBox::Attack, owner);
            }
            if (!Rom(b, box)) {
                break;
            }
        }
    }
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            AddAll(out, b, At(p), p, false);
        }
        for (uint32_t n = 0; n < kThrownCount; n++) {
            const uint32_t at = kThrown + kObjectSize * n;
            if (fight::Byte(b, at + kFlags) & 1) {
                AddAll(out, b, at, fight::Byte(b, at + kFlags) & 0x40 ? 1 : 0, true);
            }
        }
    }

    float Scale(const Board &b) {
        return static_cast<float>(0x100 - fight::Word(b, kZoom)) / 256.0f;
    }

    fight::Facts Facts() {
        fight::Facts f;
        f.fighting = Fighting;
        f.selectAfterJoin = 2620; // (its How to play, then the select screen)
        f.chosen = [](const Board &b, int p) { return fight::Word(b, kChosen + 2 * static_cast<uint32_t>(p)) == 1; };
        f.round = [](const Board &b) { return fight::Word(b, kRoundsBefore) + 1; };
        f.screenX = [](const Board &b, int p) { return static_cast<int>(static_cast<float>(ScreenX(b, At(p)) - kMiddle) * Scale(b)) + kMiddle; };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, At(p) + kY) < kGround; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, At(p) + kState) & 0x20) == 0; };
        f.life = [](const Board &b, int p) { return kLifeFull - fight::Word(b, At(p) + kDamage); };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, At(p) + kDamage, static_cast<uint16_t>(kLifeFull - life)); };
        f.lifeFull = kLifeFull;
        f.fillPower = [](Board &b, int p) { fight::SetWord(b, At(p) + kCharge, kLifeFull); };
        f.clockValue = [](const Board &b) { return static_cast<int>(fight::Byte(b, kClock)); };
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kClock) != 0xFF) {
                fight::SetByte(b, kClock, 0x99);
            }
        };
        f.act = [](const Board &b, int p) {
            const int doing = fight::Word(b, At(p) + kDoing);
            return fight::Byte(b, At(p) + kAttacks) & 0x08 ? fight::Act::Busy
                   : doing < 0x2E                          ? fight::Act::Free
                   : doing < 0x32                          ? fight::Act::Guard
                   : doing < 0x58                          ? fight::Act::Hit
                                                           : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) {
            fight::SetByte(b, At(p) + kComputer, 0);
            fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1);
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotAttack;
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            if (Scale(b) >= 1.0f) {
                return false;
            }
            z.scale = Scale(b);
            z.x = kMiddle;
            z.y = GroundY(b);
            return true;
        };
        f.strip = {1, 40};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                // The zoom wanted in D0: the stage shown at (256 - it) / 256, 320 pixels of it at 0 and all its 640 at 128.
                // The wider picture has as much in it zoomed out less, and all of it at 93
                AddHook(0x00E222, "wide zoom", [](M68K &c) {
                    if (fight::WideArena(static_cast<Board &>(c.bus))) {
                        const int zoom = 256 - (256 - static_cast<int>(c.d[0] & 0xFFFF)) * NeoVideo::kWideWidth / NeoVideo::kWidth;
                        c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(std::clamp(zoom, 0, 93));
                    }
                    return false;
                });
                AddHook(kBoxTest, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        // (its own driver: a number up to EF is a sound, from F0 a command and its parameter)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0xDD, 0xEE, 0x00};
        g.soundtrack.prefixFrom = 0xF0;
        g.soundtrack.prefixFadeCmd = 0xF5;
        g.soundtrack.prefixEndCmd = 0xF0;
        g.soundtrack.noopZero = true;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
