// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Turf Masters: its facts for the sports games' toolkit (runtime/sports.h): a round that begins at any of the course's 18
// holes, holes that never run out, no wind, and aids for the swing, the putt and the penalties.
//
// Work RAM notes (68000 A6 = 0x100000; from the game's 68000 code, checked in RAM logs of scripted rounds):
//   0x10D4BC (u16) : the hole, 1 to 18; a round sets it to 1 (00F48E, 059F26) and each hole played adds one (058660)
//   0x10D572 (u8)  : the holes player 1 may still play (3 for the first coin; one less as each ends, more for a birdie), 0x10D573
//                    player 2's; at none, "Continue?"
//   0x106FE0 (u16) : the wind, metres a second (made for each shot, 056E80 to 056FAE); 0x106FE2 (u16) where it blows, 0 to 15
//   0x107006 (u8)  : player 1's shot on this hole, from 1
//   0x10EBE4 (u8)  : how the swing's impact was: 0 good, 1 too late, 2 too early (0727DC to 0727F0)
//   0x106FD6 (u16) : the club's kind, 3 the putter; 0x107082 (u8) negative: the ball is on the green
//   0x102C68, 0x102C6C (16.16) : where the ball is; 0x10D4C6, 0x10D4CA the hole
//   0x102C40, 0x102C44 (16.16) : how fast it goes: it moves a sixteenth of it a frame (007446)
//   0x10EB9C, 0x10EBA0 (16.16) : which way the shot is aimed, a length of 1 (00BD42)
//   0x107076 (u32) : the score of who plays, whose third byte is the strokes (06CE14: one more for a penalty)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kHole = 0x10D4BC, kHolesLeft = 0x10D572, kWind = 0x106FE0;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kRoundPc = 0x00F49E;  // a round is set up, at the course's first hole
    constexpr uint32_t kCoursePc = 0x059F2E; // and again as the course is loaded
    constexpr uint32_t kWindPc = 0x056FAE;  // the wind of the next shot is made
    constexpr uint32_t kImpactPc = 0x0727F8;  // the impact has been judged
    constexpr uint32_t kBreakPc = 0x00B100;   // how hard the green's slope pulls the ball
    constexpr uint32_t kNoBreakPc = 0x00B112; // ... and where that is used (D0)
    constexpr uint32_t kPuttMovedPc = 0x009694; // a putted ball's speed for the frame is made: friction, then the slope
    constexpr uint32_t kAimPc = 0x00BDC6;     // the aim is about to be used
    constexpr uint32_t kPenaltyPc = 0x06CE14; // a stroke is added: out of bounds, or in the water
    constexpr uint32_t kImpact = 0x10EBE4, kClub = 0x106FD6, kLie = 0x107082, kScoreOf = 0x107076;
    constexpr uint32_t kBall = 0x102C68, kCup = 0x10D4C6, kSpeed = 0x102C40, kAim = 0x10EB9C;
    constexpr int kPutter = 3;
    constexpr int kHoles = 18;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int Hole(const Board &b) {
        const int hole = Word(b, kHole);
        return Started(b) && (Byte(b, kHolesLeft) || Byte(b, kHolesLeft + 1)) && hole >= 1 && hole <= kHoles ? hole - 1 : -1;
    }
    bool Playing(Board &b) {
        return Hole(b) >= 0;
    }

    enum { kKeepHoles, kNoWind, kGoodImpact, kNoBreak, kPuttPower, kPuttAim, kNoPenalty }; // (Facts::aids, in order)

    // Start at hole: the round's first hole becomes the one chosen
    bool RoundSetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kHoles && Started(b) && Word(b, kHole) == 1) {
            SetWord(b, kHole, static_cast<uint16_t>(want + 1));
        }
        return false;
    }
    bool WindMade(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kNoWind) && Started(b)) {
            SetWord(b, kWind, 0);
        }
        return false;
    }
    // The swing's impact is a good one, wherever the meter was stopped
    bool ImpactJudged(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kGoodImpact) && Started(b)) {
            SetByte(b, kImpact, 0);
        }
        return false;
    }
    // The green does not pull the ball aside: as where the green is flat
    bool SlopePulls(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (!sports::AidOn(b, kNoBreak) || !Started(b)) {
            return false;
        }
        c.d[0] = 0;
        c.pc = kNoBreakPc;
        return true;
    }
    bool PenaltyGiven(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kNoPenalty) && Started(b)) {
            const uint32_t strokes = sports::Long(b, kScoreOf) + 2;
            SetByte(b, strokes, static_cast<uint8_t>(Byte(b, strokes) - 1)); // (the game's code adds it back)
        }
        return false;
    }

    // Places and speeds are 16.16 numbers, a pair of them side by side
    struct Pair {
        int32_t x, y;
    };
    Pair PairAt(const Board &b, uint32_t address) {
        return {static_cast<int32_t>(sports::Long(b, address)), static_cast<int32_t>(sports::Long(b, address + 4))};
    }
    void SetPair(Board &b, uint32_t address, Pair p) {
        for (int i = 0; i < 2; i++) {
            const uint32_t v = static_cast<uint32_t>(i ? p.y : p.x), at = address + 4u * static_cast<uint32_t>(i);
            SetWord(b, at, static_cast<uint16_t>(v >> 16));
            SetWord(b, at + 2, static_cast<uint16_t>(v));
        }
    }
    Pair Between(Pair from, Pair to) {
        return {static_cast<int32_t>(static_cast<uint32_t>(to.x) - static_cast<uint32_t>(from.x)),
                static_cast<int32_t>(static_cast<uint32_t>(to.y) - static_cast<uint32_t>(from.y))};
    }
    int32_t Length(Pair p) {
        const int64_t x = p.x, y = p.y;
        const uint64_t square = static_cast<uint64_t>(x * x) + static_cast<uint64_t>(y * y);
        uint64_t root = 0;
        for (uint64_t bit = 1ull << 31; bit; bit >>= 1) { // (whole numbers: the same on every machine)
            if ((root + bit) * (root + bit) <= square) {
                root += bit;
            }
        }
        return static_cast<int32_t>(root < 0x7FFFFFFF ? root : 0x7FFFFFFF);
    }
    // `p` made `length` long
    Pair Along(Pair p, int32_t length) {
        const int64_t now = Length(p);
        return now ? Pair{static_cast<int32_t>(static_cast<int64_t>(p.x) * length / now), static_cast<int32_t>(static_cast<int64_t>(p.y) * length / now)}
                   : Pair{0, 0};
    }

    // The putter is turned to the hole as each shot is lined up and played
    bool AimUsed(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kPuttAim) && Started(b) && Word(b, kClub) == kPutter) {
            const Pair way = Between(PairAt(b, kBall), PairAt(b, kCup));
            if (Length(way) > 0x100) {
                SetPair(b, kAim, Along(way, 0x10000));
            }
        }
        return false;
    }

    // Every putt is hit just as hard as it takes to reach the hole. Its speed is made again each frame from the way there
    // is still to go: the friction leaves it `kept` of its speed a frame, of which it moves a sixteenth, so the speed that
    // runs out in a distance is 16 * (1 - kept) of it; and a little more, to drop in. A putt aimed past the hole stops
    // beside it. The board's feature words hold the putt (they are in every save state).
    enum { kPuttLeft = 48, kPuttX, kPuttY, kPuttAway }; // (runtime/sports.cpp uses the first few)
    bool PuttMoved(M68K &c) {
        constexpr int32_t kStill = 0x100, kThere = 0x1999, kOver = 0x5C29, kJump = 0x20000;
        constexpr uint32_t kFriction = 0x007346 + 16 * kPutter + 12; // (the table 0097EE reads)
        Board &b = static_cast<Board &>(c.bus);
        if (!sports::AidOn(b, kPuttPower) || !Started(b) || !(Byte(b, kLie) & 0x80)) {
            return false;
        }
        uint32_t(&kept)[64] = b.featureWords;
        const Pair ball = PairAt(b, kBall), speed = PairAt(b, kSpeed);
        if (Length(speed) <= kStill) {
            return false;
        }
        const Pair way = Between(ball, PairAt(b, kCup));
        const bool away = static_cast<int64_t>(way.x) * speed.x + static_cast<int64_t>(way.y) * speed.y <= 0;
        const int32_t moved = Length(Between({static_cast<int32_t>(kept[kPuttX]), static_cast<int32_t>(kept[kPuttY])}, ball));
        int32_t left = static_cast<int32_t>(kept[kPuttLeft]);
        if (left == 0 || moved > kJump) { // (a new putt)
            left = Length(way);
            kept[kPuttAway] = away;
        } else if (kept[kPuttAway]) { // (hit away from the hole: as far as the hole is, and there it stops)
            left -= moved;
        } else {
            left = away ? 0 : Length(way);
        }
        kept[kPuttX] = static_cast<uint32_t>(ball.x);
        kept[kPuttY] = static_cast<uint32_t>(ball.y);
        if (left <= kThere) {
            kept[kPuttLeft] = 0;
            SetPair(b, kSpeed, {0, 0});
            return false;
        }
        kept[kPuttLeft] = static_cast<uint32_t>(left);
        const int64_t friction = static_cast<int64_t>(c.bus.Read16(kFriction)) << 16 | c.bus.Read16(kFriction + 2);
        SetPair(b, kSpeed, Along(speed, static_cast<int32_t>(((0x10000 - friction) * 16 * left >> 16) + kOver)));
        return false;
    }

    void KeepHoles(Board &b) {
        if (!Playing(b)) {
            return;
        }
        for (uint32_t side = 0; side < 2; side++) {
            const uint8_t left = Byte(b, kHolesLeft + side);
            if (Byte(b, kBiosPlayers + side) == 1 && left > 0 && left < 3) {
                SetByte(b, kHolesLeft + side, 3);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kHoles; i++) {
            f.stages.push_back("Hole " + std::to_string(i));
        }
        f.stageLabel = "Start at hole";
        f.stageHelp = "A new round starts at the hole chosen and goes on from there (Off: as the board, from the first).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kRoundPc, "round set up", RoundSetUp);
                AddHook(kCoursePc, "course loaded", RoundSetUp);
                AddHook(kWindPc, "wind made", WindMade);
                AddHook(kImpactPc, "impact judged", ImpactJudged);
                AddHook(kBreakPc, "slope pulls", SlopePulls);
                AddHook(kPuttMovedPc, "putt moved", PuttMoved);
                AddHook(kAimPc, "aim used", AimUsed);
                AddHook(kPenaltyPc, "penalty given", PenaltyGiven);
            }
        };
        f.stage = Hole;
        f.playing = Playing;
        f.aids = {
            {"keep_holes", "Holes never run out", "The round goes on however the last hole went: no Continue screen", KeepHoles},
            {"no_wind", "No wind", "Every shot is made in still air", nullptr},
            {"good_impact", "Perfect impact", "Every swing meets the ball well, wherever the meter is stopped. How hard you hit is still yours", nullptr},
            {"no_break", "Greens without break", "The slope of the green doesn't turn a putt", nullptr},
            {"putt_power", "Perfect putt power", "Every putt is hit as hard as it takes to reach the hole. The aim is still yours", nullptr},
            {"putt_aim", "Putts aimed at the hole", "The putter always points at the hole", nullptr},
            {"no_penalty", "No penalty strokes", "Out of bounds and the water cost no stroke", nullptr},
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Nazca, 0x0084, 0, 0, 0x36, 0x06, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
