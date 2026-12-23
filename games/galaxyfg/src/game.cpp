// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Galaxy Fight: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays. Most of
// that code is in the cartridge's second MB, at 200000.
//
//   101000, 101116   the fighters:
//     +04, +08       across the stage and the height off the ground (longs, in 1/256 pixel, 0 the stage's middle)
//     +0C            bit 0: facing left
//     +0E            what it is doing (its animation's number): under 27 standing, moving or jumping, 27 to 2A a guard, 2B to
//                    5E hit, down or getting up, from 5F an attack
//     +12            its picture's number (times 4)
//     +1C            its frame's record in the program: +10 the attack's kind (0 none), +12 how many times it can hit
//     +30            1 once its attack has hit; +32 the hits its attack has left
//     +3C            its life (a word, FFF0 full); +7E the rounds it has won
//   1012A8, 1013C0   what player 1 and player 2 have thrown: four of 46 bytes each, 00 (a word) nonzero while there
//   1019B6           for each side, from whose pictures its boxes are taken (four bytes apart; 0A and 0C later the two's thrown)
//   101230, 101234   the camera's place, across and up, as the fighters'; 10124C the zoom, less one (FF full size)
//   101258           1 while a round is fought
//   1051B0           the round's clock (a word, 60 down)
//   105C2C, 105C2D   7 while a side chooses its character
// A picture's boxes (2002CE) are six numbers: three where it can be hit, one unused here, its attack, and the one that pushes;
// each is a box of the table at 2E1B3A: from, how wide, from how far up, how high (0 none).
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x101000, kFighterSize = 0x116;
    constexpr uint32_t kThrown[] = {0x1012A8, 0x1013C0}, kThrownSize = 0x46, kThrownCount = 4;
    constexpr uint32_t kPictures = 0x1019B6, kCameraX = 0x101230, kCameraY = 0x101234, kZoom = 0x10124C, kFought = 0x101258, kClock = 0x1051B0;
    constexpr uint32_t kChoosing = 0x105C2C, kPlayerIn = 0x10FDB6, kUserMode = 0x10FDAF;
    // In a fighter's block (and what is thrown's)
    constexpr uint32_t kX = 0x04, kY = 0x08, kFacing = 0x0C, kDoing = 0x0E, kPicture = 0x12, kFrame = 0x1C, kHasHit = 0x30, kHitsLeft = 0x32, kLife = 0x3C,
                       kWon = 0x7E;
    // The program's tables
    constexpr uint32_t kBoxLists = 0x201478, kBoxTable = 0x2E1B3A;
    constexpr int kLifeFull = 0xFFF0, kClockFull = 60;
    constexpr float kMiddleX = 160, kMiddleY = 112;

    uint32_t At(int player) {
        return kFighters + kFighterSize * static_cast<uint32_t>(player);
    }
    int Unsigned(const Board &b, uint32_t address) {
        return fight::Word(b, address) & 0xFFFF;
    }
    // (a place in 1/256 pixel)
    float Place(const Board &b, uint32_t address) {
        const uint32_t v = static_cast<uint32_t>(Unsigned(b, address)) << 16 | static_cast<uint32_t>(Unsigned(b, address + 2));
        return static_cast<float>(static_cast<int32_t>(v)) / 256.0f;
    }
    // The program, its second MB too
    uint8_t Rom(const Board &b, uint32_t address) {
        const size_t at = address >= 0x200000 && address < 0x300000 ? b.l.bankBase + (address & 0xFFFFF) : address;
        return at < b.program.size() ? b.program[at] : 0;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }
    uint32_t RomLong(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(RomWord(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(RomWord(b, address + 2) & 0xFFFF);
    }

    float Scale(const Board &b) {
        return static_cast<float>(fight::Word(b, kZoom) + 1) / 256.0f;
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && fight::Word(b, kFought) == 1 && fight::GameRunning(b, At(0));
    }

    void Add(std::vector<HitBox> &out, const Board &b, uint32_t at, uint32_t list, int slot, HitBox::Kind kind, int owner) {
        const int number = RomWord(b, list + 2 * static_cast<uint32_t>(slot)) & 0xFFFF;
        if (!number) {
            return;
        }
        const uint32_t box = kBoxTable + 8 * static_cast<uint32_t>(number);
        const float from = static_cast<float>(RomWord(b, box)), width = static_cast<float>(RomWord(b, box + 2));
        const float up = static_cast<float>(RomWord(b, box + 4)), height = static_cast<float>(RomWord(b, box + 6));
        const float x = Place(b, at + kX) - Place(b, kCameraX) + kMiddleX, y = kMiddleY + Place(b, kCameraY) - Place(b, at + kY);
        const float left = fight::Word(b, at + kFacing) & 1 ? x - from - width + 1 : x + from;
        HitBox found{left, y - up - height, left + width, y - up, kind};
        found.owner = static_cast<uint8_t>(owner);
        out.push_back(found);
    }
    uint32_t List(const Board &b, uint32_t at, uint32_t pictures) {
        const uint32_t lists = RomLong(b, kBoxLists + static_cast<uint32_t>(Unsigned(b, kPictures + pictures)));
        return RomLong(b, lists + static_cast<uint32_t>(Unsigned(b, at + kPicture)));
    }
    // (its attack: 2A6B58)
    bool Attacks(const Board &b, uint32_t at) {
        const uint32_t frame = static_cast<uint32_t>(Unsigned(b, at + kFrame)) << 16 | static_cast<uint32_t>(Unsigned(b, at + kFrame + 2));
        return !fight::Word(b, at + kHasHit) && Rom(b, frame + 0x10) && (Rom(b, frame + 0x12) || fight::Word(b, at + kHitsLeft));
    }

    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            const uint32_t at = At(p), list = List(b, at, 4 * static_cast<uint32_t>(p));
            for (int slot = 0; slot < 3; slot++) {
                Add(out, b, at, list, slot, HitBox::Hurt, p);
            }
            Add(out, b, at, list, 5, HitBox::Push, p);
            if (Attacks(b, at)) {
                Add(out, b, at, list, 4, HitBox::Attack, p);
            }
            for (uint32_t n = 0; n < kThrownCount; n++) {
                const uint32_t thrown = kThrown[p] + kThrownSize * n;
                if (fight::Word(b, thrown) && Attacks(b, thrown)) {
                    Add(out, b, thrown, List(b, thrown, p ? 0x0C : 0x0A), 4, HitBox::ShotAttack, p);
                }
            }
        }
    }

    // How far apart the fighters may be, 384 pixels (their distance in D2 as a step is allowed or not), at the farthest zoom,
    // B0: as much more as the wider picture shows of the stage there
    bool WideApart(M68K &c) {
        if (fight::WideArena(static_cast<Board &>(c.bus))) {
            constexpr uint32_t kMore = NeoVideo::kMargin * 2 * 256 / (0xB0 + 1) * 256;
            c.d[2] -= std::min(c.d[2], kMore);
        }
        return false;
    }

    fight::Facts Facts() {
        fight::Facts f;
        f.fighting = Fighting;
        f.selectAfterJoin = 2560; // (its How to play, then the select screen)
        f.chosen = [](const Board &b, int p) { return fight::Byte(b, kChoosing + static_cast<uint32_t>(p)) != 7; };
        f.round = [](const Board &b) { return fight::Word(b, At(0) + kWon) + fight::Word(b, At(1) + kWon) + 1; };
        f.screenX = [](const Board &b, int p) { return static_cast<int>((Place(b, At(p) + kX) - Place(b, kCameraX)) * Scale(b) + kMiddleX); };
        f.airborne = [](const Board &b, int p) { return Place(b, At(p) + kY) > 0; };
        f.facingRight = [](const Board &b, int p) { return (fight::Word(b, At(p) + kFacing) & 1) == 0; };
        f.life = [](const Board &b, int p) { return Unsigned(b, At(p) + kLife); };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, At(p) + kLife, static_cast<uint16_t>(life)); };
        f.lifeFull = kLifeFull;
        f.clockValue = [](const Board &b) { return fight::Word(b, kClock); };
        f.holdClock = [](Board &b) { fight::SetWord(b, kClock, kClockFull); };
        f.act = [](const Board &b, int p) {
            const int doing = Unsigned(b, At(p) + kDoing);
            return doing < 0x27 ? fight::Act::Free : doing < 0x2B ? fight::Act::Guard : doing < 0x5F ? fight::Act::Hit : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) { fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1); };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotAttack;
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            if (Scale(b) >= 1.0f) {
                return false;
            }
            z.scale = Scale(b);
            z.x = kMiddleX;
            z.y = kMiddleY;
            return true;
        };
        // The stage goes round every 64 columns, sprites 52 to 115 (the first 28 again after them): 32 are chained and shown,
        // their X written again line by line
        f.strip = {52, 143};
        f.strip.turn = 64;
        // (the first side's attack tried)
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x25081E, "wide walls", WideApart);
                AddHook(0x2A6B58, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6FB3, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
