// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Karnov's Revenge: its facts for the training mode (runtime/fight.h).
//
// Each address here was found in this game's own 68000 code by the routine that uses it, and checked in its RAM as it
// plays. The game is Data East's own, unlike any other here: its fighters' boxes come from the table of their animation
// frames (one table for all of them), and it has no power gauge.
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    // The two fighters' blocks (0038F2: 103670 and 103870)
    constexpr uint32_t kPlayer1 = 0x103670, kSpace = 0x200;
    uint32_t Block(int player) {
        return kPlayer1 + static_cast<uint32_t>(player) * kSpace;
    }
    // In a fighter's block: which way it faces (bit 0 of +21: left), its animation frame, how it is held (+30: its
    // controls, 0C left or right), who plays it and whether it has chosen (+B8: 80 the computer, 02 chosen), its marks
    // (+BF: 20 its attack has landed, 04 it cannot be hit), its place (x, and its height above the floor), its state,
    // its attack's strength (+140, 0 none), its life (+147, FF full: 003F7E) and the life its bar shows (+148: 00482A), a
    // throw's hold (+14F: how much further its box reaches)
    constexpr uint32_t kFlip = 0x21, kFrame = 0x22, kControls = 0x30, kWho = 0xB8, kMarks = 0xBF, kX = 0xC0, kHeight = 0xC4,
                       kState = 0xD0, kStrength = 0x140, kLife = 0x147, kLifeShown = 0x148, kReach = 0x14F;
    // The camera (103424 across, 103428 down) and the stage's shake (106928), as the fighters are drawn: 009DAA
    constexpr uint32_t kCameraX = 0x103424, kCameraY = 0x103428, kShake = 0x106928;
    // The round's clock: seconds (99 at the start), then ticks of the second counted down (00456E)
    constexpr uint32_t kClock = 0x103A70;
    // What the game is at (1 the select screen, 2 a fight), its step there (0 as the fight is set up), the rounds of the
    // match fought so far, and the BIOS's mode (BIOS_USER_MODE: 2 a game, 1 its title and demo)
    constexpr uint32_t kPhase = 0x106908, kStep = 0x10690A, kRoundsFought = 0x10100C, kUserMode = 0x10FDAF;
    // The animation frames, 30 bytes each, by the frame's number; in one, four bytes a box: the body that pushes (+04),
    // where it may be hit (+08 to +20, seven), its attack (+24) and its throw (+28): the box tests 015C20 and 016924
    constexpr uint32_t kFrames = 0x37010, kFrameSize = 0x30;
    // Projectiles: four, 40 bytes each (015D62): its kind, its marks (+01: 01 there, 04 player 2's, 10 spent), whether it
    // hits (+0B: 04; 08 its second box), which way it faces, its place; its box by its kind, two each
    constexpr uint32_t kShots = 0x1064F0, kShotSize = 0x40, kShotBoxes = 0x15CF2;

    uint8_t Data(const Board &b, uint32_t at) {
        return at < b.program.size() ? b.program[at] : 0;
    }
    bool Fighting(const Board &b) {
        return fight::GameRunning(b, kPlayer1) && fight::Byte(b, kUserMode) == 2 && fight::Word(b, kPhase) == 2 &&
               fight::Byte(b, kStep) != 0;
    }

    // Where a thing is on the screen: across, and its floor
    int ScreenX(const Board &b, uint32_t at) {
        return fight::Word(b, at) - fight::Word(b, kCameraX);
    }
    int ScreenY(const Board &b, uint32_t at) {
        return 208 - fight::Word(b, at) + fight::Word(b, kCameraY) + fight::Word(b, kShake);
    }
    // A box: its middle from the owner's place (across as for a fighter facing right, and down; signed), half its width
    // and half its height (01612A). All four 0: none
    void Add(const Board &b, std::vector<HitBox> &out, HitBox::Kind kind, int owner, uint32_t box, int x, int y, bool left, int reach = 0) {
        const int across = static_cast<int8_t>(Data(b, box)), down = static_cast<int8_t>(Data(b, box + 1));
        const int wide = Data(b, box + 2) + reach, high = Data(b, box + 3);
        if (!across && !down && !Data(b, box + 2) && !high) {
            return;
        }
        const int mx = left ? x - across : x + across, my = y + down;
        HitBox h{static_cast<float>(mx - wide), static_cast<float>(my - high), static_cast<float>(mx + wide), static_cast<float>(my + high), kind};
        h.owner = static_cast<uint8_t>(owner);
        out.push_back(h);
    }

    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            const uint32_t at = Block(p);
            const uint32_t frame = kFrames + static_cast<uint32_t>(fight::Word(b, at + kFrame) & 0xFFFF) * kFrameSize;
            const int x = ScreenX(b, at + kX), y = ScreenY(b, at + kHeight);
            const bool left = (fight::Byte(b, at + kFlip) & 1) != 0;
            const uint8_t marks = fight::Byte(b, at + kMarks), reach = fight::Byte(b, at + kReach);
            Add(b, out, HitBox::Push, p, frame + 0x04, x, y, left);
            if (!(marks & 0x04)) {
                for (uint32_t box = 0x08; box <= 0x20; box += 4) {
                    Add(b, out, HitBox::Hurt, p, frame + box, x, y, left);
                }
            }
            // (an attack that has landed is tested no more)
            if (!(marks & 0x20)) {
                Add(b, out, HitBox::Attack, p, frame + 0x24, x, y, left, reach);
            }
            // (a throw: left or right held as the attack comes, or a throwing move's own)
            if (reach || ((fight::Byte(b, at + kControls) & 0x0C) && fight::Byte(b, at + kStrength))) {
                Add(b, out, HitBox::Throw, p, frame + 0x28, x, y, left, reach);
            }
        }
        for (uint32_t n = 0; n < 4; n++) {
            const uint32_t at = kShots + n * kShotSize;
            const uint8_t marks = fight::Byte(b, at + 1), hits = fight::Byte(b, at + 0x0B);
            if (!(marks & 0x01) || (marks & 0x10) || !(hits & 0x04)) {
                continue;
            }
            const uint32_t box = kShotBoxes + static_cast<uint32_t>(fight::Byte(b, at)) * 8 + ((hits & 0x08) ? 4 : 0);
            Add(b, out, HitBox::ShotAttack, (marks & 0x04) ? 1 : 0, box, ScreenX(b, at + 0x10), ScreenY(b, at + 0x14),
                (fight::Byte(b, at + 0x0D) & 1) != 0);
        }
    }

    fight::Facts Facts() {
        fight::Facts f;
        // (Start training: the select screen is shown 1630 frames after both players have joined, nothing pressed: its How
        // to play first)
        f.selectAfterJoin = 1640;
        f.selecting = [](const Board &b) { return fight::Byte(b, kUserMode) == 2 && fight::Word(b, kPhase) == 1; };
        f.chosen = [](const Board &b, int p) { return (fight::Byte(b, Block(p) + kWho) & 0x02) != 0; };
        f.fighting = Fighting;
        f.round = [](const Board &b) { return fight::Word(b, kRoundsFought) + 1; };
        f.screenX = [](const Board &b, int p) { return ScreenX(b, Block(p) + kX); };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, Block(p) + kHeight) > 0; };
        f.facingRight = [](const Board &b, int p) { return !(fight::Byte(b, Block(p) + kFlip) & 1); };
        f.life = [](const Board &b, int p) { return static_cast<int>(fight::Byte(b, Block(p) + kLife)); };
        f.setLife = [](Board &b, int p, int life) {
            fight::SetByte(b, Block(p) + kLife, static_cast<uint8_t>(life));
            // (the bar is drawn only as it goes down: left one step to go, it is drawn once more, at this life)
            fight::SetByte(b, Block(p) + kLifeShown, static_cast<uint8_t>(life + 1));
        };
        f.lifeFull = 0xFF;
        f.clockValue = [](const Board &b) { return fight::Word(b, kClock); };
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kClock) < 99) {
                fight::SetByte(b, kClock, 99);
            }
        };
        f.act = [](const Board &b, int p) {
            // (its state: 0 to 3 standing, crouching, walking and jumping; 4 and 5 its guard; from 20 its moves; the others
            // hit, thrown, down and getting up, but 7 to 9, its poses)
            const int state = fight::Word(b, Block(p) + kState);
            if (state <= 3) {
                return fight::Act::Free;
            }
            if (state <= 5) {
                return fight::Act::Guard;
            }
            return state >= 0x20 || (state >= 7 && state <= 9) ? fight::Act::Busy : fight::Act::Hit;
        };
        f.givenToPerson = [](Board &b, int p) {
            const uint32_t who = Block(p) + kWho;
            fight::SetByte(b, who, static_cast<uint8_t>(fight::Byte(b, who) & 0x7F));
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::Throw | 1u << HitBox::ShotAttack;
        // (where the game tests its boxes, throws first, then the fighters' attacks and the projectiles': an attack that
        // lands is marked there)
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x015BDC, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::DataEast, 0x7100, 0, 0, 0, 0x15, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
