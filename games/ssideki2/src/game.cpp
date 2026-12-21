// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Super Sidekicks 2 (1994, SNK): facts for the arcade sports toolkit (runtime/sports.h).
//
// Work RAM notes (from RAM logs of a scripted match; the engine is the first game's, its tables moved):
//   0x104450 (u32)     : the ball's object; objects are 0x100 long, each with its name at +0x10 ("ball" and a word
//                        for what it does: "norm", "Apas", "Goal" while a goal is shown), the players "OPa 2".."OPa 11"
//                        and "OPb 2".."OPb 11", the keeper "Keeper A"
//   0x1044C4, 0x1044C8 : the goals of the team on the left and on the right (binary; 0x015D76 adds one when the ball is in the net)
//   0x100B42 (u16)     : the match's frame counter (one a frame while the match is on; the match ends at about 8800)
//   0x10FDAF (u8)      : the BIOS's mode (2 a game), 0x10FDB6, 0x10FDB7 (u8) a person plays each side
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SWord;
    using sports::Word;

    constexpr uint32_t kBall = 0x104450, kGoals = 0x1044C4, kTimer = 0x100B42;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;

    uint32_t LongAt(const Board &b, uint32_t a) {
        return static_cast<uint32_t>(Word(b, a)) << 16 | Word(b, a + 2);
    }

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2;
    }

    // The ball's object is where its pointer says and has its name
    bool OnPitch(const Board &b) {
        const uint32_t ball = LongAt(b, kBall);
        return ball >= 0x100000 && ball < 0x110000 && LongAt(b, ball + 0x10) == 0x62616C6C /* ball */;
    }

    bool InMatch(const Board &b) {
        return InGame(b) && OnPitch(b);
    }

    // (the whole match, the goals and dead balls too: a match replay is one file a match)
    bool Playing(Board &b) {
        return InMatch(b);
    }

    void Lives(const Board &b, int out[2]) {
        out[0] = Byte(b, kGoals);
        out[1] = Byte(b, kGoals + 4);
    }

    int Round(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }

    int Match(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }

    void GivenToPerson(Board &b, int side) {
        if (side == 0 || side == 1) {
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
        }
    }

    // The counter stays where it is: the match goes on
    void InfiniteTime(Board &b) {
        if (Playing(b)) {
            sports::SetWord(b, kTimer, 0x0400);
        }
    }

    // ---- The boxes: each object keeps where it is on the picture (+0x68 across, +0x6C down; 0x00135C works them out) ----
    constexpr float kLeft = 0, kTop = -16;

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InMatch(b)) {
            return;
        }
        for (uint32_t o = 0x101100; o < 0x102D00; o += 0x100) {
            const uint32_t name = LongAt(b, o + 0x10);
            const bool ball = name == 0x62616C6C && o == LongAt(b, kBall);
            const bool keeper = name == 0x4B656570 /* Keep */, a = name == 0x4F506120 /* OPa */, bb = name == 0x4F506220 /* OPb */;
            if (!(ball || keeper || a || bb) || LongAt(b, o) == 0 || (Byte(b, o + 0x41) & 0x10)) {
                continue;
            }
            const bool right = bb || (keeper && Byte(b, o + 0x16) == 0 && LongAt(b, o + 0x14) == 0x65722042 /* er B */);
            const float sx = static_cast<float>(SWord(b, o + 0x68)), sy = static_cast<float>(SWord(b, o + 0x6C)) - (ball ? 4.0f : 0.0f);
            const float r = ball ? 3.0f : 2.0f;
            out.push_back({sx - r + kLeft, sy - r + kTop, sx + r + kLeft, sy + r + kTop,
                           ball ? HitBox::Bullet : (right ? HitBox::Body : HitBox::Ship), static_cast<uint8_t>(right ? 1 : 0)});
        }
    }

    // To the match: coin, Start, then the buttons through the menus and the team's name
    int UnseenTo(Board &b, int) {
        if (b.frame >= 4500 || InMatch(b)) {
            return -1;
        }
        if (b.frame < 800) {
            return 0;
        }
        const uint64_t t = (b.frame - 800) % 70;
        if (Byte(b, kBiosPlayers) == 0) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0;
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.playing = Playing;
        f.unseenTo = UnseenTo;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Body | 1u << HitBox::Bullet;
        f.boxNames = {
            {HitBox::Ship, "Left team", "The players of the team on the left of the score: a point each, where the game has them on the picture."},
            {HitBox::Body, "Right team", "The players of the team on the right of the score: a point each, where the game has them on the picture."},
            {HitBox::Bullet, "Ball", "The ball, where the game has it on the picture."},
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // (SNK's sound driver: its command-type table in M1, type 2 the music; 20 stops it, 0A fades it)
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5D5E, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
