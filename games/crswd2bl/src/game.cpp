// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Crossed Swords II (1995, ADK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A6 = 0x100000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x106208 (u8)            : the scene; the table at 0439B0 says which comes after each. 18, 1B, 1E, 21, 24, 27 hex are the
//                              maps before the story's six acts, 01 is the choice of a mode; 0x106209 (u8) : its step
//   0x103000, 0x103080       : the players: +72 (u16) health; +70 (u8) level, health when full by level at 015B94
//   0x106240, 0x1062A0 (u8)  : 1 = that player plays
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

    constexpr uint32_t kScene = 0x106208, kSceneStep = 0x106209;
    constexpr uint32_t kPlayers = 0x103000, kPlayerSize = 0x80, kHealth = 0x72, kLevel = 0x70, kFullTable = 0x015B94;
    constexpr uint32_t kPlays = 0x106240, kPlaysSize = 0x60;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kActs = 6;
    constexpr uint8_t kMaps[kActs] = {0x18, 0x1B, 0x1E, 0x21, 0x24, 0x27};
    // Which act each scene from 0A on is part of, 1-6
    constexpr uint8_t kFirstScene = 0x0A;
    constexpr uint8_t kActOf[] = {
        1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,           // 0A-15
        1, 2, 1, 2, 3, 2, 3, 4, 3, 4, 5, 4, 5, 6, 5, 6, 6, 6}; // 16-27

    constexpr uint32_t kStoryPc = 0x043A3E; // the story was chosen and its first map set (043A2A), or the choice goes on

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint8_t scene = Byte(b, kScene);
        return InGame(b) && scene >= kFirstScene && scene < kFirstScene + sizeof kActOf ? kActOf[scene - kFirstScene] - 1 : -1;
    }

    // The story begins with the map before the act chosen
    bool Story(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int act = beat::TargetStage(b);
        if (InGame(b) && act >= 0 && act < kActs && Byte(b, kSceneStep) == 0 && Byte(b, kScene) == kMaps[0]) {
            SetByte(b, kScene, kMaps[act]);
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = kPlayers + side * kPlayerSize, table = kFullTable + 2u * (Byte(b, player + kLevel) & 0xF);
            const uint16_t full = static_cast<uint16_t>(b.program[table] << 8 | b.program[table + 1]);
            if (CurrentStage(b) >= 0 && Byte(b, kPlays + side * kPlaysSize) == 1 && Word(b, player + kHealth) != 0 && Word(b, player + kHealth) < full) {
                SetWord(b, player + kHealth, full);
            }
        }
    }

    // Hit boxes: a blow is tested only by how far along the scene the two stand from one another (01CC6C, a spell 01D540, a
    // hold 01DBBC), 128 of the game's units a point of the picture, and that they are near or far alike; how high they are is
    // not, so a box is as high as its fighter's picture. +3A, +3E (s32) where its feet are, +42 (s8) its picture's top, in
    // 256s; +2A (u8) who it is, +2B (u8) 1 = an enemy, +4F (u8) the blow's reach
    constexpr uint32_t kReach = 0x01CDE2, kWidth = 0x01CE62, kSpellReach = 0x01D65A, kHoldReach = 0x01DC92, kCannotBeHit = 0x01CDDC;
    constexpr uint32_t kEnemies = 0x103500, kViewUp = 0x1070E8, kViewAcross = 0x1070EC;
    constexpr int kEnemyCount = 4;
    constexpr uint32_t kBlowPc = 0x01CBB0;  // a blow (A5's) is tested
    constexpr uint32_t kSpellPc = 0x01D568; // a spell (A5's) against A0
    constexpr uint32_t kHoldPc = 0x01DBE4;  // an enemy (A5) reaches for a player

    HitBox BoxAt(const Board &b, uint32_t fighter, int left, int right, HitBox::Kind kind) {
        const auto place = [&](uint32_t at, uint32_t view, int from) {
            return static_cast<float>(static_cast<uint16_t>(static_cast<int>(Long(b, fighter + at) + Long(b, view)) + from)) / 128;
        };
        const float x = place(0x3E, kViewAcross, 0x9000) - 128, foot = 352 - place(0x3A, kViewUp, 0x5400);
        HitBox out{};
        out.x0 = x - static_cast<float>(left) / 128, out.x1 = x + static_cast<float>(right) / 128;
        // (one at the back is drawn smaller, +27 (u8) of 255, and lower for it: its feet are on the same ground)
        const float smaller = static_cast<float>(255 - Byte(b, fighter + 0x27));
        out.y0 = foot - static_cast<float>(static_cast<int8_t>(Byte(b, fighter + 0x42)) * 2) + smaller * 144 / 256, out.y1 = foot + smaller;
        out.kind = kind;
        return out;
    }
    int Rom(const Board &b, uint32_t at) {
        return b.program[at] << 8 | b.program[at + 1];
    }
    bool Blow(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        const uint32_t reach = kReach + Byte(b, c.a[5] + 0x2B) * 64u + (Byte(b, c.a[5] + 0x4F) & 0xF) * 4u;
        beat::Strike(b, c.a[5], BoxAt(b, c.a[5], Rom(b, reach), Rom(b, reach + 2), HitBox::Attack));
        return false;
    }
    bool Spell(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        const int reach = Rom(b, kSpellReach + Byte(b, c.a[5] + 0x2B) * 32u + (Byte(b, c.a[5] + 0x4F) & 0xF) * 2u);
        beat::Strike(b, c.a[5], BoxAt(b, c.a[5], reach, reach, HitBox::ShotAttack));
        return false;
    }
    bool Hold(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        const int reach = Rom(b, kHoldReach + Byte(b, c.a[5] + 0x2A) * 2u);
        beat::Strike(b, c.a[5], BoxAt(b, c.a[5], reach, reach, HitBox::Throw));
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (CurrentStage(b) < 0) {
            return;
        }
        for (uint32_t i = 0; i < 2 + kEnemyCount; i++) {
            const uint32_t fighter = i < 2 ? kPlayers + i * kPlayerSize : kEnemies + (i - 2) * kPlayerSize;
            bool can = Byte(b, fighter + 0x28) != 0 && Word(b, fighter + 0x5C) == 0 && Word(b, fighter + kHealth) != 0;
            for (uint32_t at = kCannotBeHit; can && b.program[at] != 0xFF; at++) { // (what it does now, +2F: down, held...)
                can = b.program[at] != Byte(b, fighter + 0x2F);
            }
            if (can) {
                const int wide = Rom(b, kWidth + Byte(b, fighter + 0x2A) * 2u);
                HitBox one = BoxAt(b, fighter, wide, wide, HitBox::Hurt);
                one.owner = static_cast<uint8_t>(i < 2 ? i : 2);
                out.push_back(one);
            }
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
        for (int i = 1; i <= kActs; i++) {
            f.stages.push_back("Act " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStoryPc, "story", Story);
                AddHook(kBlowPc, "blow tested", Blow);
                AddHook(kSpellPc, "spell tested", Spell);
                AddHook(kHoldPc, "hold tested", Hold);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Throw | 1u << HitBox::ShotAttack;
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
