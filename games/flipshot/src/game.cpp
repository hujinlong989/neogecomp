// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Battle Flip Shot: its facts for the 1v1 games' toolkit (runtime/sports.h). Played alone it is six opponents, one after the
// other (Start at opponent); of two players it is a match, with match replays, taking over a side and online sets.
//
// Work RAM notes (found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x10241C (u16) : who plays: 0x0200 = 1P alone, 0x0202 = two players
//   0x10241E (u16) : 1 while the sides can be moved (the character select too)
//   0x103356 (u16) : what the game is at: 5 = a court's rounds, 6 = the ending
//   0x10335A (u16) : the opponents beaten (006B56)
//   0x1033A8, AA   : rounds 1P / 2P won (007B60)
//   0x103444, 7A   : the two sides: +0 the character, +4 across, +6 down the screen (words)
//   0x10365A, 5C   : the ball, across and down
//   0x1037AE (u8)  : the clock, in decimal digits, from 99
// What the ball meets (00F6FA): it is 11 pixels each way; a side's shield is a box of the table at 2711A (by character, then
// side: from, to, from, to), and its body what is behind that, to 11 pixels back.
#include "../../../runtime/hit_boxes.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <string>

namespace neogecomp {

using sports::Byte;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kPlayers = 0x10241C, kMoves = 0x10241E, kStep = 0x103356, kBeaten = 0x10335A, kWins = 0x1033A8, kClock = 0x1037AE;
    constexpr uint32_t kSides[] = {0x103444, 0x10347A}, kBall = 0x10365A, kShields = 0x02711A;
    constexpr int kTop = 16; // the picture's first line, in the game's own
    constexpr int kOpponents = 6;
    // The first opponent is about to be looked up
    constexpr uint32_t kNextPc = 0x0093F2;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, 0x10FDB6) == 1 || Byte(b, 0x10FDB7) == 1);
    }
    bool InMatch(const Board &b) {
        return Started(b) && Word(b, kPlayers) == 0x0202 && Word(b, kStep) == 5;
    }
    bool Playing(const Board &b) {
        return Started(b) && Word(b, kStep) == 5 && Word(b, kMoves) == 1;
    }
    bool MatchPlaying(Board &b) {
        return InMatch(b) && Playing(b);
    }
    void Lives(const Board &b, int out[2]) {
        out[0] = Word(b, kWins);
        out[1] = Word(b, kWins + 2);
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kWins) + Word(b, kWins + 2) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }
    int CurrentOpponent(const Board &b) {
        return Started(b) && Word(b, kPlayers) != 0x0202 && Word(b, kStep) == 5 ? Word(b, kBeaten) : -1;
    }

    // Start at opponent: a game's first one becomes the one chosen
    bool Next(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kOpponents && Word(b, kPlayers) != 0x0202 && Word(b, kBeaten) == 0) {
            SetWord(b, kBeaten, static_cast<uint16_t>(want));
        }
        return false;
    }

    uint32_t RomLong(const Board &b, uint32_t a) {
        return a + 3 < b.program.size() ? static_cast<uint32_t>(b.program[a]) << 24 | static_cast<uint32_t>(b.program[a + 1]) << 16 |
                                              static_cast<uint32_t>(b.program[a + 2]) << 8 | b.program[a + 3]
                                        : 0;
    }
    void Add(std::vector<HitBox> &out, int left, int top, int right, int bottom, HitBox::Kind kind, int owner) {
        HitBox box{static_cast<float>(left), static_cast<float>(top), static_cast<float>(right), static_cast<float>(bottom), kind};
        box.owner = static_cast<uint8_t>(owner);
        out.push_back(box);
    }
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        if (!Playing(b)) {
            return;
        }
        for (int side = 0; side < 2; side++) {
            const uint32_t at = kSides[side];
            const int x = static_cast<int16_t>(Word(b, at + 4)), y = static_cast<int16_t>(Word(b, at + 6)) - kTop;
            const uint32_t shield = RomLong(b, RomLong(b, kShields + 4u * Word(b, at)) + 4u * static_cast<uint32_t>(side));
            const auto edge = [&](uint32_t n) { return static_cast<int16_t>(RomLong(b, shield + 2 * n) >> 16); };
            Add(out, x + edge(0), y + edge(2), x + edge(1), y + edge(3), HitBox::Attack, side);
            Add(out, side ? x + edge(1) : x - 11, y - 3, side ? x + 10 : x + edge(0), y + 6, side ? HitBox::Body : HitBox::Ship, side);
        }
        const int x = static_cast<int16_t>(Word(b, kBall)), y = static_cast<int16_t>(Word(b, kBall + 2)) - kTop;
        Add(out, x - 5, y - 5, x + 6, y + 6, HitBox::Bullet, 0);
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kOpponents; i++) {
            f.stages.push_back("Opponent " + std::to_string(i));
        }
        f.stageLabel = "Start at opponent";
        f.stageHelp = "A new game played alone starts at the opponent chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNextPc, "next opponent", Next);
            }
        };
        f.stage = CurrentOpponent;
        f.infiniteTime = [](Board &b) {
            if (Playing(b)) {
                SetWord(b, kClock, static_cast<uint16_t>(0x9900 | Byte(b, kClock + 1)));
            }
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Body | 1u << HitBox::Attack | 1u << HitBox::Bullet;
        f.boxNames = {{HitBox::Ship, "First side", "Where the ball meets the player on the left."},
                      {HitBox::Body, "Second side", "Where the ball meets the player on the right."},
                      {HitBox::Attack, "Shields", "Where each side's shield sends the ball back."},
                      {HitBox::Bullet, "Ball", "The ball."}};
        f.playing = MatchPlaying;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x63E5, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
