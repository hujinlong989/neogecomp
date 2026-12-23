// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Mr. Do!: its facts for the action games' toolkit (runtime/runngun.h): a training mode that begins at any round, hit
// boxes, a score attack and the cheats.
//
// Work RAM notes (found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x100028 (u16) : the game's step: 7 = a round being played
//   0x10460A, 0C   : the world, from 0 to 6, and its round, from 0 to 3; the last one's clearing is the game's end (00B9D6)
//   0x10464E, 50   : each player's: 2 = playing, 3 = a life lost, 4 = no more
//   0x104652, 56   : the scores (u32); 0x10465A, 5C : lives to spare
//   0x100E40, 0x1C bytes a player : +4 across, +6 down, +8 (u16) what it does (1..7 alive; 0x14 = its death is over), +0x14
//                    (u16) frames for which nothing harms it (027EDC)
//   0x100E78, 0x30 bytes a player : its ball: +0 thrown, +2 across, +4 down; it hits an enemy within 8 (027A78)
//   0x100F44, 0x2C bytes each, six : the enemies: +0 across, +2 down, +4 what they do, +0x28 harmless; one harms a player
//                    within 10 along the way it goes, across or down (027EE4)
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

#include <cstring>

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetWord;
    using runngun::Word;

    constexpr uint32_t kStep = 0x100028, kWorld = 0x10460A, kRound = 0x10460C, kStates = 0x10464E, kScore = 0x104652, kLives = 0x10465A;
    constexpr uint32_t kPlayers = 0x100E40, kPlayerSize = 0x1C, kBalls = 0x100E78, kBallSize = 0x30;
    constexpr uint32_t kEnemies = 0x100F44, kEnemySize = 0x2C, kEnemyCount = 6;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kPlaying = 7;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 28;
    constexpr int kLeft = -16, kTop = -24; // the picture's corner, in the game's own

    // How to play, whose pages the world counts, has just ended or been passed, the world cleared after it (073370, 0733DE)
    constexpr uint32_t kPassedPc = 0x073378, kEndedPc = 0x0733F6;
    constexpr uint16_t kHowToPlayOver = 0x1A;

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool InStage(const Board &b) {
        return InGame(b) && Word(b, kStep) == kPlaying && Word(b, kWorld) < 7;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Word(b, kWorld) * 4 + Word(b, kRound) : -1;
    }
    bool Alive(const Board &b, uint32_t side) {
        const uint16_t doing = Word(b, kPlayers + side * kPlayerSize + 8);
        return InStage(b) && Word(b, kStates + side * 2) == 2 && doing < 8;
    }

    // Start at stage
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage > 0 && stage < kStages && Word(b, kStep) == kHowToPlayOver) {
            SetWord(b, kWorld, static_cast<uint16_t>(stage / 4));
            SetWord(b, kRound, static_cast<uint16_t>(stage % 4));
        }
        return false;
    }

    void Invincible(Board &b, bool on) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t safe = kPlayers + side * kPlayerSize + 0x14;
            if (on && Alive(b, side) && Word(b, safe) < 2) {
                SetWord(b, safe, 2);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (InStage(b) && Word(b, kStates + side * 2) == 2 && Word(b, kLives + side * 2) < 2) {
                SetWord(b, kLives + side * 2, 2);
            }
        }
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const auto add = [&](uint32_t at, int across, int down, HitBox::Kind kind, int owner) {
            const int x = static_cast<int16_t>(Word(b, at)) - kLeft, y = static_cast<int16_t>(Word(b, at + 2)) - kTop;
            HitBox box{static_cast<float>(x - across), static_cast<float>(y - down), static_cast<float>(x + across + 1),
                       static_cast<float>(y + down + 1), kind, 2};
            box.owner = static_cast<uint8_t>(owner);
            out.push_back(box);
        };
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = kPlayers + side * kPlayerSize, ball = kBalls + side * kBallSize;
            if (Alive(b, side) && (Word(b, player + 0x14) == 0 || runngun::Protected(b))) {
                add(player + 4, 1, 1, HitBox::Ship, static_cast<int>(side));
            }
            if (Word(b, ball) != 0) {
                add(ball + 2, 8, 8, HitBox::Shot, static_cast<int>(side));
            }
        }
        for (uint32_t n = 0; n < kEnemyCount; n++) {
            const uint32_t enemy = kEnemies + n * kEnemySize;
            const uint16_t doing = Word(b, enemy + 4);
            const bool there = doing != 0 && !(doing >= 7 && doing <= 13 && doing != 11) && doing < 16;
            if (there && Word(b, enemy + 0x28) == 0) {
                add(enemy, 10, 0, HitBox::Body, 2);
                add(enemy, 0, 10, HitBox::Body, 2);
            }
        }
    }

    // A coin, Start, and A through how to play; score attack is player 1's from Start
    int UnseenTo(Board &b, int stage, bool) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : InStage(b))) {
            return -1;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        if (!InGame(b)) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t % 20 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    runngun::Facts Facts() {
        runngun::Facts f;
        for (int i = 1; i <= kStages; i++) {
            f.stages.push_back("Round " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kPassedPc, "how to play passed", NewGame);
                AddHook(kEndedPc, "how to play over", NewGame);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteLives = InfiniteLives;
        f.score = [](const Board &b) { return InGame(b) ? Long(b, kScore) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Shot);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4D82, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
