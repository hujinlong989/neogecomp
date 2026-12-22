// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// NAM-1975 (1990, SNK): its facts for the action games' toolkit (runtime/runngun.h): a training mode that begins at any
// scene, hit boxes, a score attack and the cheats.
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x103F72 (u16)       : the scene, 1 to 19; bit 15: it is about to begin (00A41E)
//   0x10109E, 0x10119E   : the two players: +0 (u8) bit 7 in play, its low four bits the men to spare; +4, +8 (u32) across
//                          and up, in 256ths of a pixel; +4C (u16) what has hit it (0 nothing); +4E (u16) grenades, BCD;
//                          +52 (u8) not 0: nothing harms it, while +53 counts to 64 times it (00C88E)
//   0x101008, 0x10100C   : their scores (u32, BCD)
//   0x1041E4, 0x100 each, 20 : the enemies and their shots: +0 (u16) bit 15 there; +4, +8 as the players'; +BF bit 4: a shot
//                          about to land, which hits a man within 16 or 24 pixels across (0121B4)
//   0x106410 (320 bytes) : which enemy each 16 x 16 pixels of the picture shows, 1 the first, a column after another,
//                          each from the ground up (003F5E fills it in); the sight's fire hits the one of its place (004306)
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::Word;

    constexpr uint32_t kScene = 0x103F72, kScores = 0x101008;
    constexpr uint32_t kPlayers[2] = {0x10109E, 0x10119E}, kHit = 0x4C, kGrenades = 0x4E, kSafe = 0x52, kSafeCount = 0x53;
    constexpr uint32_t kEnemies = 0x1041E4, kEnemySize = 0x100, kEnemyCount = 20, kCells = 0x106410;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kBegins = 0x8000, kGrenadesFull = 0x10;
    constexpr uint64_t kBooted = 300;
    constexpr int kScenes = 19;
    // The scenes that are played (the others tell the story or lead from one to the next)
    constexpr uint16_t kPlayed[] = {1, 4, 5, 8, 9, 12, 13, 16, 17, 18};
    constexpr int kStages = sizeof kPlayed / sizeof kPlayed[0];

    constexpr uint32_t kFirstScenePc = 0x00A878, kLoadScenePc = 0x00A88C; // a new game's first scene set, and its colours

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint16_t scene = Word(b, kScene);
        if (InGame(b) && scene >= 1 && scene <= kScenes) {
            for (int i = kStages; i-- > 0;) {
                if (scene >= kPlayed[i]) {
                    return i;
                }
            }
        }
        return -1;
    }
    bool InStage(const Board &b) {
        return CurrentStage(b) >= 0;
    }
    bool Plays(const Board &b, uint32_t player) {
        return InStage(b) && (Byte(b, player) & 0x80) != 0;
    }

    // Start at scene: the first of a new game is the chosen one, and so are the colours loaded for it
    bool FirstScene(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Word(b, kScene) == (kBegins | 1)) {
            SetWord(b, kScene, static_cast<uint16_t>(kBegins | kPlayed[stage]));
        }
        return false;
    }
    bool LoadScene(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        if (runngun::TargetStage(b) > 0 && InGame(b)) {
            c.d[0] = Word(b, kScene);
        }
        return false;
    }

    void Invincible(Board &b, bool on) {
        for (const uint32_t player : kPlayers) {
            if (on && Plays(b, player)) {
                SetByte(b, player + kSafe, 1);
                SetByte(b, player + kSafeCount, 0);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (const uint32_t player : kPlayers) {
            const uint8_t men = Byte(b, player);
            if (Plays(b, player) && (men & 0xF) < 2) {
                SetByte(b, player, static_cast<uint8_t>((men & 0xF0) | 2));
            }
        }
    }
    void InfiniteBombs(Board &b) {
        for (const uint32_t player : kPlayers) {
            if (Plays(b, player) && Word(b, player + kGrenades) < kGrenadesFull) {
                SetWord(b, player + kGrenades, kGrenadesFull);
            }
        }
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const auto add = [&](int x0, int y0, int x1, int y1, HitBox::Kind kind, int owner) {
            HitBox box{static_cast<float>(x0), static_cast<float>(y0), static_cast<float>(x1), static_cast<float>(y1), kind, 2};
            box.owner = static_cast<uint8_t>(owner);
            out.push_back(box);
        };
        const auto across = [&](uint32_t at) { return static_cast<int32_t>(Long(b, at + 4)) >> 8; };
        const auto down = [&](uint32_t at) { return 240 - (static_cast<int32_t>(Long(b, at + 8)) >> 8); };
        for (int side = 0; side < 2; side++) {
            const uint32_t player = kPlayers[side];
            if (Plays(b, player) && Word(b, player + kHit) == 0 && (Byte(b, player + kSafe) == 0 || runngun::Protected(b))) {
                add(across(player), down(player) - 32, across(player) + 1, down(player), HitBox::Ship, side);
            }
        }
        for (uint32_t n = 0; n < kEnemyCount; n++) {
            const uint32_t enemy = kEnemies + n * kEnemySize;
            if ((Byte(b, enemy) & 0x80) != 0 && (Byte(b, enemy + 0xBF) & 0x10) != 0) {
                add(across(enemy) - 16, down(enemy) - 16, across(enemy) + 17, down(enemy), HitBox::Bullet, 2);
            }
        }
        // (cells of one enemy down a column, one box)
        for (int column = 0; column < 20; column++) {
            for (int row = 0; row < 16;) {
                const uint8_t whose = Byte(b, kCells + static_cast<uint32_t>(column * 16 + row));
                int end = row + 1;
                while (end < 16 && Byte(b, kCells + static_cast<uint32_t>(column * 16 + end)) == whose) {
                    end++;
                }
                if (whose != 0 && whose <= kEnemyCount) {
                    add(column * 16, 240 - end * 16, column * 16 + 16, 240 - row * 16, HitBox::Body, 2);
                }
                row = end;
            }
        }
    }

    // A coin, Start, and A through how to play and the story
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
            f.stages.push_back("Scene " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kFirstScenePc, "first scene", FirstScene);
                AddHook(kLoadScenePc, "first scene's colours", LoadScene);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteLives = InfiniteLives;
        f.infiniteBombs = InfiniteBombs;
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, kScores)) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Bullet);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xF4DA, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
