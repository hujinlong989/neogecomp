// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Savage Reign: its facts for the training mode (runtime/fight.h).
//
// Kizuna Encounter (games/kizuna) came after it and is built the same way; each address here was found in Savage Reign's own
// 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
// The game's work RAM base (its a5) is 108000. Its objects are blocks of 100 bytes from 100000: a block's first long is its
// routine and the 8 bytes at +10 its name ("FIGHTER ", "SEL CUR1"; the first byte 0: the block is free). What it keeps:
//   108110           what the game is doing: "GAME" a fight, "SELECT" the select screens (How to play with them)
//   108466, 108467   each side a person's (FF), else the computer's; 1081C0, 1081C1 the same as the game last saw them
//   10846A, 10846E   the fighters' blocks (a long each)
//   108490, 108491   the rounds each has won; 1084AA the rounds fought before this one
//   1084A8           the clock: its seconds (BCD), then the frames left of the second
//   10966A, 10966E   the camera: the screen's left edge and how far it has risen; 109672, 109674 the zoom across and down
//                    (FF full size); 109676, 109678 the place in the stage the zoom is about
//   109666           which things make an object's boxes smaller: bit 0B of its block's bit 3 its depth, bit 4 the zoom undone
//   10AFEE, 10AFF0   the objects whose boxes are to be tested this frame: how many, and the low word of each
// In a block:
//   0A bit 0 it meets nothing; 0B bit 2 facing left; 20 x, 24 how far towards the back of the stage, 28 its height; 2C, 2E its
//   size across and up (FF full); 36 whose it is (1 and 2 a person's side 1 and 2, 4 and 8 a computer's; more bits for what
//   is no fighter);
//   3A, 3B  what it is doing: 00 standing, walking (01), crouching (02), jumping (03 to 05), guarding (06), hit, an attack
//           from 30, a guard hit (36); 3A 80 in the second part of an attack
//   57  how many boxes, and from 58 the boxes, 6 bytes each: the type (bit 7: it has met something), the strength, left,
//       right, bottom and top from the object's place in steps of 4 pixels, signed, across as for one facing right;
//   93 bit 1 an attack, 2 guarding, 3 hit, 5 crouching, 6 in the air;
//   94  life (F0 full); 9A what is left of its being dazed; A6 not negative: nothing hits it yet
#include "../../../runtime/fight.h"
#include "../../../runtime/edges_wide.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace neogecomp {

namespace {
    constexpr uint32_t kUserMode = 0x10FDAF, kTask = 0x108110, kPersons = 0x108466, kPersonsSeen = 0x1081C0, kBlocks = 0x10846A;
    constexpr uint32_t kWins = 0x108490, kClock = 0x1084A8, kRoundsBefore = 0x1084AA;
    constexpr uint32_t kShrinks = 0x109666, kCameraX = 0x10966A, kCameraY = 0x10966E, kZoom = 0x109672, kZoomX = 0x109676, kZoomY = 0x109678;
    constexpr uint32_t kTestedCount = 0x10AFEE, kTestedList = 0x10AFF0;
    // In a block
    constexpr uint32_t kGone = 0x0A, kFlips = 0x0B, kStarted = 0x0C, kName = 0x10, kX = 0x20, kDepth = 0x24, kHeight = 0x28, kSizeX = 0x2C, kSizeY = 0x2E;
    constexpr uint32_t kSide = 0x36, kDoing = 0x3A, kBoxCount = 0x57, kBoxes = 0x58, kStateIs = 0x93, kLife = 0x94, kSafe = 0xA6;
    constexpr int kFull = 0xF0, kFront = 0x30;
    // The routine that ends an object, and the one that tests the boxes
    constexpr uint32_t kEndObject = 0x01DF62, kBoxTest = 0x02070E;
    // The line of the picture the stage's height 0 is on
    constexpr int kBottom = 240;

    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    uint32_t Block(const Board &b, int player) {
        return Long(b, kBlocks + 4u * static_cast<uint32_t>(player));
    }
    bool Named(const Board &b, uint32_t at, const char *name) {
        return std::memcmp(&b.ram[at & 0xFFFF], name, std::strlen(name)) == 0;
    }
    bool IsFighter(const Board &b, uint32_t at) {
        return at >= 0x100000 && at < 0x108000 && !(at & 0xFF) && Named(b, at + kName, "FIGHTER ");
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && Named(b, kTask, "GAME") && IsFighter(b, Block(b, 0)) && IsFighter(b, Block(b, 1)) &&
               fight::GameRunning(b, Block(b, 0));
    }
    // (the select screen's two cursors: 6 as they are moved, 7 once pressed)
    uint32_t Cursor(const Board &b, int p) {
        for (uint32_t at = 0x100000; at < 0x108000; at += 0x100) {
            if (Named(b, at + kName, p ? "SEL CUR2" : "SEL CUR1")) {
                return at;
            }
        }
        return 0;
    }
    bool Selecting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && Named(b, kTask, "SELECT") && Cursor(b, 0);
    }
    bool Chosen(const Board &b, int p) {
        const uint32_t cursor = Cursor(b, p);
        return cursor && fight::Byte(b, cursor + kStarted) == 7;
    }

    fight::Act ActOf(const Board &b, int p) {
        const uint32_t at = Block(b, p);
        const int doing = fight::Word(b, at + kDoing) & 0xFFFF;
        const uint8_t is = fight::Byte(b, at + kStateIs);
        // (hit, falling, lying down and getting up)
        if ((is & 0x08) || (doing >= 0x07 && doing < 0x30) || doing == 0x50) {
            return fight::Act::Hit;
        }
        if (doing == 0x36) {
            return fight::Act::Guard;
        }
        return doing < 0x07 && !(is & 0x02) ? fight::Act::Free : fight::Act::Busy;
    }

    // The boxes the game tests this frame, as its own test (02070E) takes them: each object of its list against each other
    // one of the other side, no further apart than 8 in depth. An attack (types 10 and up) meets a body's types but 3; two
    // bodies push each other away
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        const int count = std::min(fight::Word(b, kTestedCount) & 0xFFFF, 128);
        // (the list is emptied as it is tested: after the frame, the fighters alone)
        const int total = count ? count : 2;
        for (int n = 0; n < total; n++) {
            const uint32_t at = count ? 0x100000u + static_cast<uint32_t>(fight::Word(b, kTestedList + 2u * static_cast<uint32_t>(n)) & 0xFFFF) : Block(b, n);
            const int boxes = fight::Byte(b, at + kBoxCount);
            if (at >= 0x108000 || !boxes || boxes > 8 || fight::Byte(b, at + kName) == 0) {
                continue;
            }
            const int side = fight::Word(b, at + kSide) & 0xF;
            const int owner = (side & 5) ? 0 : 1;
            const bool fighter = at == Block(b, owner);
            const int depth = fight::Word(b, at + kDepth);
            if (!fighter && std::abs(depth - fight::Word(b, Block(b, 1 - owner) + kDepth)) >= 8) {
                continue;
            }
            // (its size, 0207E4)
            const uint8_t flags = fight::Byte(b, at + kFlips), shrinks = fight::Byte(b, kShrinks);
            int sizeX = fight::Byte(b, at + kSizeX), sizeY = fight::Byte(b, at + kSizeY);
            if (shrinks) {
                const int by = 0x100 - (std::max(0, depth - kFront) >> 1);
                if ((flags & 8) && by < 0x100 && by > 0) {
                    sizeX = sizeX * by >> 8, sizeY = sizeY * by >> 8;
                }
                if (flags & 0x10) {
                    sizeX = (sizeX << 8) / (fight::Byte(b, kZoom) + 1), sizeY = (sizeY << 8) / (fight::Byte(b, kZoom + 2) + 1);
                }
            }
            sizeX++, sizeY++;
            const int x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
            const int y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kHeight) - (depth >> 1);
            for (int i = 0; i < boxes; i++) {
                const uint32_t one = at + kBoxes + 6u * static_cast<uint32_t>(i);
                const uint8_t type = fight::Byte(b, one);
                auto part = [&](uint32_t k, int size) { return (static_cast<int8_t>(fight::Byte(b, one + k)) * 4 * size) >> 8; };
                int x0 = part(2, sizeX), x1 = part(3, sizeX);
                const int y0 = part(4, sizeY), y1 = part(5, sizeY);
                if (flags & 4) {
                    const int t = x0;
                    x0 = -x1, x1 = -t;
                }
                auto add = [&](HitBox::Kind kind) {
                    if (x1 <= x0 || y1 <= y0) {
                        return;
                    }
                    HitBox box{static_cast<float>(x + x0), static_cast<float>(y - y1), static_cast<float>(x + x1 + 1), static_cast<float>(y - y0 + 1), kind};
                    box.owner = static_cast<uint8_t>(owner);
                    out.push_back(box);
                };
                // (an attack that has met something is tested no more)
                if (type & 0x80) {
                    continue;
                }
                const bool gone = fight::Byte(b, at + kGone) & 1;
                if (type >= 0x10) {
                    if (!gone) {
                        add(fighter ? HitBox::Attack : HitBox::ShotAttack);
                    }
                    continue;
                }
                if (fighter && i == 0) {
                    add(HitBox::Push);
                }
                if (type == 3 || gone || !(fight::Byte(b, at + kSafe) & 0x80)) {
                    continue;
                }
                add(fighter ? HitBox::Hurt : HitBox::ShotHurt);
            }
        }
    }

    fight::Facts Facts() {
        fight::Facts f;
        f.selectAfterJoin = 2480;
        f.selecting = Selecting;
        f.chosen = Chosen;
        f.fighting = Fighting;
        f.round = [](const Board &b) { return fight::Byte(b, kRoundsBefore) + 1; };
        f.screenX = [](const Board &b, int p) { return fight::Word(b, Block(b, p) + kX) - fight::Word(b, kCameraX); };
        f.airborne = [](const Board &b, int p) { return (fight::Byte(b, Block(b, p) + kStateIs) & 0x40) != 0; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, Block(b, p) + kFlips) & 4) == 0; };
        // (the fighters' blocks are gone as soon as a round is over: who has won more says who won the match)
        f.life = [](const Board &b, int p) {
            if (!IsFighter(b, Block(b, p))) {
                return fight::Byte(b, kWins + static_cast<uint32_t>(p)) > fight::Byte(b, kWins + static_cast<uint32_t>(1 - p)) ? kFull : 0;
            }
            return std::max(0, fight::Word(b, Block(b, p) + kLife));
        };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, Block(b, p) + kLife, static_cast<uint16_t>(life)); };
        f.lifeFull = kFull;
        f.clockValue = [](const Board &b) { return fight::Word(b, kClock) & 0xFFFF; };
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kClock) > 0 && fight::Byte(b, kClock) < 0x60) {
                fight::SetByte(b, kClock, 0x60);
            }
        };
        f.act = ActOf;
        // (a side the computer plays has two objects of its own, "ENE COM " and "ENE CONT", that write the side's controls:
        // they are ended as the game ends an object, the side's others are made a person's, and so is the side)
        f.givenToPerson = [](Board &b, int p) {
            const int person = 1 << p, computer = 4 << p;
            for (uint32_t at = 0x100000; at < 0x108000; at += 0x100) {
                const int side = fight::Word(b, at + kSide);
                if ((side & 0xF) != computer) {
                    continue;
                }
                if (Named(b, at + kName, "ENE CO")) {
                    fight::SetWord(b, at, static_cast<uint16_t>(kEndObject >> 16));
                    fight::SetWord(b, at + 2, static_cast<uint16_t>(kEndObject & 0xFFFF));
                } else if (Named(b, at + kName, "FIGHTER ") || Named(b, at + kName, "COMMAND ") || Named(b, at + kName, "SHADOW ")) {
                    fight::SetWord(b, at + kSide, static_cast<uint16_t>((side & ~0xF) | person));
                }
            }
            // (as last seen too, or the game takes it for a challenger who joins)
            fight::SetByte(b, kPersons + static_cast<uint32_t>(p), 0xFF);
            fight::SetByte(b, kPersonsSeen + static_cast<uint32_t>(p), 0xFF);
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack;
        // (the picture zooms out as the fighters part: a place's distance from 109676 and 109678 shrunk)
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            const int across = fight::Byte(b, kZoom), down = fight::Byte(b, kZoom + 2);
            if (across == 0xFF && down == 0xFF) {
                return false;
            }
            z.scale = static_cast<float>(across + 1) / 256.0f;
            z.scaleY = static_cast<float>(down + 1) / 256.0f;
            z.x = static_cast<float>(fight::Word(b, kZoomX) - fight::Word(b, kCameraX));
            z.y = static_cast<float>(kBottom + fight::Word(b, kCameraY) - fight::Word(b, kZoomY));
            return true;
        };
        // (the game's one box test, after every object has run)
        f.strip = {1, 40};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x01FCC6, "wide edges", fight::WideEdges<0x109772, 0x109774, kZoom, 640>);
                AddHook(kBoxTest, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x792E, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D |
                                 1u << 0x1E;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
