// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Bang Bead: its facts for the 1v1 games' toolkit (runtime/sports.h). Played alone it is seven opponents, one after the other
// (Start at opponent); of two players it is a match, with match replays, taking over a side and online sets.
//
// Work RAM notes (found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x1004EE (u16) : 1 while the sides can be moved
//   0x103CB2 (u16) : 1 = a match of two players, 0 = played alone (013C92)
//   0x103CB6 (u16) : the opponents beaten (013F92); 0x103CB8 : the rounds played
//   0x103D04, 06   : rounds 1P / 2P won in a match
//   0x1044C8, CA   : the clock's two digits; 0x1044CC : frames to its next second; 0x1044D4 : its frames left
//   0x102C9A, 2D68 : the two sides; 0x10344C, 14 of 0x50 bytes: the targets; 0x10336E (a pointer; 009EC0) : the ball. In each:
//                    +4 across and +8 down (longs, in 1/65536 pixel), +0x2E how many boxes, +0x30 where they are, ten bytes
//                    each: from across, from down, how wide, how high, and whether it counts (013274); a target's +0x3E: there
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
    constexpr uint32_t kMoves = 0x1004EE, kMatch = 0x103CB2, kBeaten = 0x103CB6, kPlayed = 0x103CB8, kWins = 0x103D04;
    constexpr uint32_t kNextSecond = 0x1044CC, kFramesLeft = 0x1044D4;
    constexpr uint32_t kSides[] = {0x102C9A, 0x102D68}, kTargets = 0x10344C, kTargetSize = 0x50, kTargetCount = 14, kBall = 0x10336E;
    constexpr int kOpponents = 7;
    constexpr int kLeft = 0x200, kTop = 16; // the picture's corner, in the game's own
    // A new game's opponents beaten have just been cleared (013CB8)
    constexpr uint32_t kNewGamePc = 0x013CDE;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && (Byte(b, 0x10FDB6) == 1 || Byte(b, 0x10FDB7) == 1);
    }
    bool InMatch(const Board &b) {
        return Started(b) && Byte(b, 0x10FDB6) == 1 && Byte(b, 0x10FDB7) == 1 && Word(b, kMatch) == 1;
    }
    bool Playing(const Board &b) {
        return Started(b) && Word(b, kMoves) == 1;
    }
    bool MatchPlaying(Board &b) {
        return InMatch(b) && Playing(b);
    }
    void Lives(const Board &b, int out[2]) {
        out[0] = Word(b, kWins);
        out[1] = Word(b, kWins + 2);
    }
    int Round(const Board &b) {
        return InMatch(b) ? 1 + Word(b, kPlayed) : 0;
    }
    int Match(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }
    int CurrentOpponent(const Board &b) {
        return Started(b) && Word(b, kMatch) == 0 ? Word(b, kBeaten) : -1;
    }

    // Start at opponent
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kOpponents) {
            SetWord(b, kBeaten, static_cast<uint16_t>(want));
        }
        return false;
    }

    uint32_t Long(const Board &b, uint32_t a) {
        return static_cast<uint32_t>(Word(b, a)) << 16 | Word(b, a + 2);
    }
    bool InRam(uint32_t a) {
        return a >= 0x100000 && a < 0x10F000;
    }
    void Add(const Board &b, std::vector<HitBox> &out, uint32_t at, HitBox::Kind kind, HitBox::Kind swung, int owner) {
        const uint32_t boxes = Long(b, at + 0x30);
        const int count = Word(b, at + 0x2E);
        if (!InRam(boxes) || count > 8) {
            return;
        }
        const int x = static_cast<int16_t>(Word(b, at + 4)) - kLeft, y = static_cast<int16_t>(Word(b, at + 8)) - kTop;
        for (int i = 0; i < count; i++) {
            const uint32_t box = boxes + 10u * static_cast<uint32_t>(i);
            if (Word(b, box + 8) == 0) {
                continue;
            }
            const auto part = [&](uint32_t n) { return static_cast<int>(static_cast<int16_t>(Word(b, box + 2 * n))); };
            const int left = x + part(0), top = y + part(1);
            HitBox found{static_cast<float>(left), static_cast<float>(top), static_cast<float>(left + part(2)), static_cast<float>(top + part(3)),
                         i == 0 || i == 3 ? swung : kind};
            found.owner = static_cast<uint8_t>(owner);
            out.push_back(found);
        }
    }
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        if (!Playing(b)) {
            return;
        }
        for (int side = 0; side < 2; side++) {
            Add(b, out, kSides[side], side ? HitBox::Body : HitBox::Ship, HitBox::Attack, side); // (the first and the last are its swing)
        }
        for (uint32_t n = 0; n < kTargetCount; n++) {
            const uint32_t at = kTargets + kTargetSize * n;
            if (Word(b, at + 0x3E)) {
                Add(b, out, at, HitBox::Zone, HitBox::Zone, n < kTargetCount / 2 ? 0 : 1);
            }
        }
        const uint32_t ball = Long(b, kBall);
        if (InRam(ball)) {
            Add(b, out, ball, HitBox::Bullet, HitBox::Bullet, 0);
        }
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
                AddHook(kNewGamePc, "new game", NewGame);
            }
        };
        f.stage = CurrentOpponent;
        f.infiniteTime = [](Board &b) {
            if (Playing(b)) {
                SetWord(b, kNextSecond, 0x5F);
                SetWord(b, kFramesLeft, 0x1600);
            }
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Body | 1u << HitBox::Attack | 1u << HitBox::Bullet | 1u << HitBox::Zone;
        f.boxNames = {{HitBox::Ship, "First side", "Where the ball meets the player on the left."},
                      {HitBox::Body, "Second side", "Where the ball meets the player on the right."},
                      {HitBox::Attack, "Swings", "Where a swing sends the ball back."},
                      {HitBox::Bullet, "Ball", "The ball."},
                      {HitBox::Zone, "Targets", "The targets along each side that are still there."}};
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4AE2, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
