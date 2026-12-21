// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters '95: its facts for the training mode (runtime/fight.h).
//
// Where KOF '95 keeps its fighters, their life, power and boxes: found in the game's own code and memory as it runs here.
// It works as KOF '94 does (games/kof94), with its own places for most of it.
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "songs.h"
#include "ngcd.h"

namespace neogecomp {

namespace {
    constexpr uint32_t kPlayer1 = 0x108100, kSpace = 0x200;
    uint32_t Block(int player) {
        return kPlayer1 + static_cast<uint32_t>(player) * kSpace;
    }
    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    // (the round's clock: seconds in BCD, then the frames of the second)
    constexpr uint32_t kClock = 0x10A836, kScreenLeft = 0x10B078;
    // The game's state: the routine it runs each frame, kept as its address. TEAM EDIT? is 03E3F6-03E7B7, the team select
    // 03E7B8-03F551, the order select to 03F75F; a match's (a round at 039C04, its KO at 039EF6, a round's entrance from 03AE4E,
    // the next fighter's coming in from 03AFA0) 039C04-03B08F
    constexpr uint32_t kState = 0x108500;
    // (bits 0 and 1: player 1 and 2 have answered TEAM EDIT?)
    constexpr uint32_t kAnswered = 0x10A78F;
    // (how many fighters each side has picked so far, 0x10 apart; it begins again for their order)
    constexpr uint32_t kPicked = 0x10A842;

    fight::KofBoxes Boxes() {
        fight::KofBoxes k;
        k.screenLeft = kScreenLeft;
        k.status = 0x7C;
        k.side = 0x130; // (1 for player 1, 2 for player 2, and bit 7 for a person)
        k.sideBit = 2;
        // (each box id's kind, from 1, by the box test's two tables at 00239C and 0023D4: 1 and 5 attack, 2 to 4 can be hit, 2
        // worn in a guard. The test goes through all four slots of both fighters)
        k.kinds = {HitBox::Attack, HitBox::Guard, HitBox::Hurt, HitBox::Hurt, HitBox::Attack};
        k.secondAttacks = true;
        // (no throw boxes: a throw goes by how far apart the fighters are)
        k.throwableBox = k.throwBox = k.throwBoxId = 0;
        k.projectiles = 0x10BF14; // (the box test's own list of what may attack)
        return k;
    }
    const fight::KofBoxes &TheBoxes() {
        static const fight::KofBoxes k = Boxes();
        return k;
    }

    // How many fighters a side picks: three, or one in a home console's Single play and Single VS (bit 0 of the byte at
    // 10A83F, set for a team: the team select's own test of it is at 03E972)
    int Picks(const Board &b) {
        return fight::Byte(b, 0x10A83F) & 1 ? 3 : 1;
    }

    fight::Facts Facts() {
        fight::Facts f;
        // Secret characters: Saisyu Kusanagi and Omega Rugal (its code at the select screen sets bit 0)
        f.secretAt = 0x10E79A;
        f.secretBits = 0x01;
        // (Start training: its How to play, then the team select, frames after both players joined, nothing pressed)
        f.selectAfterJoin = 1360;
        f.selecting = [](const Board &b) {
            const uint32_t state = Long(b, kState);
            return state >= 0x03E3F6 && state < 0x03F760;
        };
        // (both sides choose at once, three times: whether to edit the team, the team, whole or fighter by fighter, then its order)
        f.chosen = [](const Board &b, int p) {
            if (Long(b, kState) < 0x03E7B8) {
                return (fight::Byte(b, kAnswered) >> p & 1) != 0;
            }
            return fight::Byte(b, kPicked + 0x10 * static_cast<uint32_t>(p)) >= Picks(b);
        };
        // (bit 7 of the side's byte is set as a person joins and clear while the computer plays it, as in KOF '94. Joining, at
        // 0020EA and 00211E, also points the side at its stick's controls, 10D7BC or 10D7D2, not the computer's made-up ones)
        f.givenToPerson = [](Board &b, int p) {
            fight::SetByte(b, Block(p) + 0x130, fight::Byte(b, Block(p) + 0x130) | 0x80);
            const uint32_t at = p ? 0x10A7F6 : 0x10A7F2;
            fight::SetWord(b, at, 0x0010);
            fight::SetWord(b, at + 2, p ? 0xD7D2 : 0xD7BC);
        };
        f.fighting = [](const Board &b) {
            const uint32_t state = Long(b, kState);
            return fight::GameRunning(b, kPlayer1) && state >= 0x039C04 && state < 0x03B090;
        };
        // (the state is a match's for the whole of a team battle, its fighters' rounds one after the other)
        f.round = [](const Board &) { return 1; };
        f.roundIsMatch = true;
        f.screenX = [](const Board &b, int p) { return fight::Word(b, Block(p) + 0x18) - fight::Word(b, kScreenLeft); };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, Block(p) + 0x26) < 214; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, Block(p) + 0x31) & 1) != 0; };
        f.life = [](const Board &b, int p) { return fight::Word(b, Block(p) + 0x120); };
        // (and the life its bar still shows, which runs down after it)
        f.setLife = [](Board &b, int p, int life) {
            fight::SetWord(b, Block(p) + 0x120, static_cast<uint16_t>(life));
            fight::SetWord(b, Block(p) + 0x122, static_cast<uint16_t>(life));
        };
        f.lifeFull = 0xCF;
        // (just short of full: 7F is MAXIMUM, which the game begins itself, with the time it lasts)
        f.fillPower = [](Board &b, int p) {
            if (fight::Word(b, Block(p) + 0x118) < 0x7E) {
                fight::SetWord(b, Block(p) + 0x118, 0x7E);
            }
        };
        f.clockValue = [](const Board &b) { return fight::Word(b, kClock) & 0xFFFF; };
        // (only the seconds, once they have begun to count down)
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kClock) < 0x60) {
                fight::SetByte(b, kClock, 0x60);
            }
        };
        // What a fighter is doing is the routine it runs each frame, kept as its address at the start of its block: 009428 is
        // standing, walking and crouching, 009BFE and 009C34 a jump with nothing done in it yet, and an attack comes out the
        // frame after it is back there (as pressing a button frame by frame shows). On the frame of a hit 007A9A stands in
        // for it, the routine itself at +AE. Bit 5 of +E3 is set while the fighter reels, is thrown, down or held in its guard,
        // and bit 2 of +E1 with it for the guard
        f.act = [](const Board &b, int p) {
            const uint32_t at = Block(p);
            uint32_t routine = Long(b, at);
            if (routine == 0x007A9A) {
                routine = Long(b, at + 0xAE);
            }
            if (routine == 0x009428 || routine == 0x009BFE || routine == 0x009C34) {
                return fight::Act::Free;
            }
            if (fight::Byte(b, at + 0xE3) & 0x20) {
                return fight::Byte(b, at + 0xE1) & 4 ? fight::Act::Guard : fight::Act::Hit;
            }
            return fight::Act::Busy;
        };
        // (+AA is set to the attack box's id on the frame it lands, and for no other: the attack itself stays out that frame,
        // where the later KOFs clear it)
        f.landed = [](const Board &b, int p) {
            const uint8_t id = fight::Byte(b, Block(p) + 0xAA);
            return id == 1 || id == 5;
        };
        f.boxes = [](const Board &b, std::vector<HitBox> &out) { fight::ReadKofBoxes(TheBoxes(), b, out); };
        f.boxKinds = fight::KofBoxKinds(TheBoxes());
        // (the routine that tests every attack against every fighter)
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x0022CE, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x72B4, 0x00, 0, 0, 0x20, 0x0A};
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1E;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
