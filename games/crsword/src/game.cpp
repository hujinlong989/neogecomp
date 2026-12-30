// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Crossed Swords (1991, Alpha Denshi): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A6 = 0x100000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x106000 (u8)            : 8 = the game's scenes run
//   0x106008 (u8)            : the scene; each scene's own code (the table at 038C28) says which comes next. 32-38 hex show the
//                              chapters' names, 39 is Stage select
//   0x1059F1 (u8)            : Stage select's choice, 0-2: from the second on a player begins a level or two up
//   0x104000, 0x104080       : the players: +5A (u16) health; +62 (u8) level, 0-15, health when full by level at 0142A8
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetByte;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kProgramStep = 0x106000, kScene = 0x106008, kChoice = 0x1059F1;
    constexpr uint32_t kPlayers = 0x104000, kPlayerSize = 0x80, kHealth = 0x5A, kLevel = 0x62, kFullTable = 0x0142A8;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kChapters = 7;
    constexpr uint8_t kRunning = 8, kFirstName = 0x32;
    // Which chapter each scene is part of, 1-7 (0: none)
    constexpr uint8_t kChapterOf[] = {
        1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 0, 3,
        3, 3, 2, 4, 4, 4, 4, 4, 5, 5, 4, 3, 4, 5, 5, 5,
        5, 3, 5, 6, 4, 4, 6, 6, 6, 6, 6, 0, 4, 4, 7, 7,
        7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 3, 5, 3,
        5, 5, 4, 0, 0, 0, 6, 0, 7, 7, 7, 7, 7, 7, 7, 0};

    constexpr uint32_t kChosenPc = 0x039F16; // Stage select's choice is made
    constexpr uint32_t kScenePc = 0x035DCC;  // a new scene is set, from:
    constexpr uint32_t kFromSelect[3] = {0x039F36, 0x039F7E, 0x039FC6};

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint8_t scene = Byte(b, kScene);
        return InGame(b) && Byte(b, kProgramStep) == kRunning && scene < sizeof kChapterOf ? kChapterOf[scene] - 1 : -1;
    }

    // Stage select offers three chapters: the chosen one instead of its choice, the players as strong as its nearest gives them
    bool Chosen(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int chapter = beat::TargetStage(b);
        if (InGame(b) && chapter >= 0 && chapter < kChapters) {
            SetByte(b, kChoice, static_cast<uint8_t>(chapter < 2 ? chapter : 2));
        }
        return false;
    }
    bool Scene(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int chapter = beat::TargetStage(b);
        const uint32_t from = Long(b, c.a[7]) & 0xFFFFFF;
        if (InGame(b) && chapter >= 0 && chapter < kChapters && (from == kFromSelect[0] || from == kFromSelect[1] || from == kFromSelect[2])) {
            SetByte(b, kScene, static_cast<uint8_t>(kFirstName + chapter));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = kPlayers + side * kPlayerSize, table = kFullTable + 2u * (Byte(b, player + kLevel) & 0xF);
            const uint16_t full = static_cast<uint16_t>(b.program[table] << 8 | b.program[table + 1]);
            if (CurrentStage(b) >= 0 && Byte(b, kBiosPlayers + side) == 1 && Word(b, player + kHealth) != 0 && Word(b, player + kHealth) < full) {
                SetWord(b, player + kHealth, full);
            }
        }
    }

    // Hit boxes: a blow is tested only by how far along the scene the two stand from one another (01DE5A, 01DEB8), 128 of the
    // game's units a point of the picture; how high they are is not, so a box is as high as its fighter's picture. +3A, +3C
    // (u16) where its feet are, +3E (u8) how high its picture is, in 256s; +2A (u8) who it is, +2D (u8) near or far
    constexpr uint32_t kReach = 0x01DE86, kReachBy = 0x01DEFE; // how near a blow must be, in 256s, by who is hit: a player's, an enemy's
    constexpr uint32_t kEnemies = 0x104500;
    constexpr int kEnemyCount = 4;
    constexpr uint32_t kBlowPc = 0x01DDB6; // a blow (A5's) is tested against A0

    HitBox BoxAt(const Board &b, uint32_t fighter, int reach, HitBox::Kind kind) {
        const float x = static_cast<float>(Word(b, fighter + 0x3C)) / 128 - 128, foot = 352 - static_cast<float>(Word(b, fighter + 0x3A)) / 128;
        HitBox out{};
        out.x0 = x - static_cast<float>(reach), out.x1 = x + static_cast<float>(reach);
        // (one at the back is drawn smaller, +27 (u8) of 255, and lower for it: its feet are on the same ground)
        const float smaller = static_cast<float>(255 - Byte(b, fighter + 0x27));
        out.y0 = foot - static_cast<float>(Byte(b, fighter + 0x3E) * 2) + smaller * 144 / 256, out.y1 = foot + smaller;
        out.kind = kind;
        return out;
    }
    bool Blow(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        beat::Strike(b, c.a[5], BoxAt(b, c.a[5], 2, HitBox::Attack));
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (CurrentStage(b) < 0) {
            return;
        }
        for (uint32_t i = 0; i < 2 + kEnemyCount; i++) {
            const uint32_t fighter = i < 2 ? kPlayers + i * kPlayerSize : kEnemies + (i - 2) * kPlayerSize;
            if (Byte(b, fighter + 0x28) == 0 || Word(b, fighter + kHealth) == 0) {
                continue;
            }
            uint32_t reach = kReach;
            if (i < 2) {
                const uint32_t by = kReachBy + (Byte(b, fighter + 0x2D) & 1) * 4u;
                reach = static_cast<uint32_t>(b.program[by + 1] << 16 | b.program[by + 2] << 8 | b.program[by + 3]);
            }
            HitBox one = BoxAt(b, fighter, b.program[(reach + Byte(b, fighter + 0x2A)) & 0xFFFFF] * 2, HitBox::Hurt);
            one.owner = static_cast<uint8_t>(i < 2 ? i : 2);
            out.push_back(one);
        }
        beat::AddStrikes(b, out);
    }

    // A coin, Start, and A through the opening; score attack is player 1's from Start
    int UnseenTo(Board &b, int stage) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : CurrentStage(b) >= 0)) {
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

    beat::Facts Facts() {
        beat::Facts f;
        for (int i = 1; i <= kChapters; i++) {
            f.stages.push_back("Chapter " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kChosenPc, "chapter chosen", Chosen);
                AddHook(kScenePc, "scene set", Scene);
                AddHook(kBlowPc, "blow tested", Blow);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x04, 0x24, 0xFF, 0}; // (24 to 3F: effects)
        g.soundtrack.effects = 1u << (0x15 - 0x04); // (one more)
        g.soundtrack.noopCmd = 0xFE;
        g.soundtrack.fadeOutCmd = 0xF8;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
