// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Digger Man (2000, Kyle Hodgetts): facts for the action games' toolkit (runtime/runngun.h).
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x1020EA (u16) : the program's step: 12 while a level is played; 0x102166 (u16) : 1 in the demonstration
//   0x102070 (u16) : the level, from 1 (0 the demonstration's); its map is one of 16, so the 17th is the first's again (04153E)
//   0x102088, 8A   : where player 1 is in the map, in pixels; +08 what is left of the energy, 81 (hex) at most, +0A the lives to
//                    spare, +0C 1 while it plays and 4 as it is lost. Player 2's from 0x1020A4
//   0x102010, 12   : where in the map the screen is; 0x102024, 0x10203A : the scores, eight digits, a byte each
//   0x105000       : the map, 32 columns of 32 places of 16 pixels, two words each: from 0100 to 01FF a creature, that takes
//                    a player beside it (04314C); 0060 fruit, 0020 treasure
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    constexpr uint32_t kStep = 0x1020EA, kDemo = 0x102166, kLevel = 0x102070, kMap = 0x105000;
    constexpr uint32_t kScreen = 0x102010, kScore = 0x102024, kFullEnergy = 0x102008;
    constexpr uint32_t kPlayers[] = {0x102088, 0x1020A4};
    constexpr uint32_t kEnergy = 0x08, kLives = 0x0A, kDoing = 0x0C;
    constexpr uint32_t kFirstPc = 0x040D6C, kFirstAlsoPc = 0x040E92; // a new game's level is about to be loaded, player 1's and 2's
    constexpr uint32_t kLost1Pc = 0x041BD4, kLost2Pc = 0x041BFC;            // each player, lost
    constexpr uint32_t kCoinsPc = 0x0403E0;                          // are there any coins?
    constexpr uint32_t kCoins = 0x101FF2, kBiosStarts = 0x10FDAC;
    constexpr uint8_t kFreePlayDip = 0x40, kStarts = 0x05;
    constexpr uint16_t kPlaying = 0x12;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 16;

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Word(b, kDemo) == 0 && Word(b, kLevel) != 0 &&
               (Word(b, kPlayers[0] + kDoing) != 0 || Word(b, kPlayers[1] + kDoing) != 0);
    }
    bool InStage(const Board &b) {
        return InGame(b) && Word(b, kStep) == kPlaying;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? (Word(b, kLevel) - 1) % kStages : -1;
    }
    bool Plays(const Board &b, uint32_t player) {
        return Word(b, player + kDoing) == 1;
    }

    bool First(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage > 0 && stage < kStages) {
            SetWord(b, kLevel, static_cast<uint16_t>(stage + 1));
        }
        return false;
    }
    bool Lost(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (!runngun::Protected(b) || !InStage(b)) {
            return false;
        }
        c.pc = static_cast<uint32_t>(Word(b, c.a[7])) << 16 | Word(b, c.a[7] + 2);
        c.a[7] += 4;
        return true;
    }

    // The game counts its own coins (0x101FF2, 04, kept in the board's backup RAM) and takes no notice of the board's free play:
    // with that on, a Start puts in the coin it is about to ask for
    bool Coins(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if ((b.dips & kFreePlayDip) == 0 && (Byte(b, kBiosStarts) & kStarts) != 0 && Byte(b, kCoins) == 0 && Byte(b, kCoins + 2) == 0) {
            runngun::SetByte(b, kCoins, 1);
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (uint32_t player : kPlayers) {
            if (InStage(b) && Plays(b, player) && Word(b, player + kEnergy) < Word(b, kFullEnergy)) {
                SetWord(b, player + kEnergy, Word(b, kFullEnergy));
            }
        }
    }
    void Invincible(Board &b, bool on) {
        for (uint32_t player : kPlayers) {
            // (nor does it starve)
            if (on && InStage(b) && Plays(b, player) && Word(b, player + kEnergy) < 4) {
                SetWord(b, player + kEnergy, 4);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t player : kPlayers) {
            if (InStage(b) && Plays(b, player) && Word(b, player + kLives) < 3) {
                SetWord(b, player + kLives, 3);
            }
        }
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const auto add = [&](int x, int y, HitBox::Kind kind, uint8_t owner) {
            const int left = x - SWord(b, kScreen), top = y - SWord(b, kScreen + 2);
            if (left > -16 && left < 320 && top > -16 && top < 224) {
                HitBox box{static_cast<float>(left), static_cast<float>(top), static_cast<float>(left + 16), static_cast<float>(top + 16), kind};
                box.owner = owner;
                out.push_back(box);
            }
        };
        for (uint32_t x = 0; x < 32; x++) {
            for (uint32_t y = 0; y < 32; y++) {
                if ((Word(b, kMap + x * 0x80 + y * 4) & 0xFF00) == 0x0100) {
                    add(static_cast<int>(x * 16), static_cast<int>(y * 16), HitBox::Body, 2);
                }
            }
        }
        for (uint8_t side = 0; side < 2; side++) {
            if (Plays(b, kPlayers[side])) {
                add(SWord(b, kPlayers[side]), SWord(b, kPlayers[side] + 2), HitBox::Ship, side);
            }
        }
    }

    uint32_t Score(const Board &b) {
        uint32_t score = 0;
        for (uint32_t digit = 0; digit < 8 && InGame(b); digit++) {
            score = score * 10 + (Byte(b, kScore + digit) % 10);
        }
        return score;
    }

    // A coin and Start
    int UnseenTo(Board &b, int stage, bool) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : InStage(b))) {
            return -1;
        }
        const uint64_t t = (b.frame - kBooted) % 80;
        if (b.frame < kBooted || InGame(b)) {
            return 0;
        }
        return t < 6 ? kUnseenCoin : t >= 40 && t < 46 ? kUnseenStart : 0;
    }

    runngun::Facts Facts() {
        runngun::Facts f;
        for (int i = 1; i <= kStages; i++) {
            f.stages.push_back("Level " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kFirstPc, "first level", First);
                AddHook(kFirstAlsoPc, "first level", First);
                AddHook(kCoinsPc, "coins", Coins);
                AddHook(kLost1Pc, "player 1 lost", Lost);
                AddHook(kLost2Pc, "player 2 lost", Lost);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.score = Score;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x21, 0x32, 0x20, 0, 0, 0, 0, 0, 0, 0x07};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
