// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Eight Man (1991, Pallas and SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x10047B (u8)      : which area is played, 0-14 (0F the ending; 10 and 11 the pictures between). The table at 0503AC has
//                        each one's stage and area in it
//   0x100481 (u8)      : 1 = being played
//   0x100482, 0x100483 : the clock: BCD, and the frames left of this count
//   0x100C00, 0x101100 : the players: +62 (u8) 1 = playing; +F0 (u32) score, BCD; +F5 (u8) bombs; +F6 (u8) health, of 3, up to
//                        5; +F7 (u8) lives, this one too
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetByte;
    using beat::Word;

    constexpr uint32_t kArea = 0x10047B, kPlaying = 0x100481, kClockFrames = 0x100483, kPlayers[2] = {0x100C00, 0x101100};
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kAreas = 15;
    constexpr uint8_t kHealthFull = 3, kLivesFull = 3;

    constexpr uint32_t kStep = 0x10047A;       // which step of the game: its table (001440) has each area's in turn
    constexpr uint32_t kBeginPc = 0x00585C;    // a new game goes on to its first area's step
    constexpr uint32_t kGoOnPc = 0x005860;     // a game goes on with the area and the step set
    constexpr uint32_t kStepOfArea = 0x00584C; // each area's step, for a game continued from a memory card

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        return InGame(b) && Byte(b, kPlaying) == 1 && Byte(b, kArea) < kAreas ? Byte(b, kArea) : -1;
    }

    // The first area of a new game: the one chosen, as a memory card's is
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int area = beat::TargetStage(b);
        if (area <= 0 || area >= kAreas || !InGame(b)) {
            return false;
        }
        SetByte(b, kArea, static_cast<uint8_t>(area));
        SetByte(b, kStep, b.program[kStepOfArea + static_cast<uint32_t>(area)]);
        c.pc = kGoOnPc;
        return true;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t player : kPlayers) {
            const uint8_t health = Byte(b, player + 0xF6);
            if (CurrentStage(b) >= 0 && health > 0 && health < kHealthFull) {
                SetByte(b, player + 0xF6, kHealthFull);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (const uint32_t player : kPlayers) {
            const uint8_t lives = Byte(b, player + 0xF7);
            if (CurrentStage(b) >= 0 && lives > 0 && lives < kLivesFull) {
                SetByte(b, player + 0xF7, kLivesFull);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (CurrentStage(b) >= 0) {
            SetByte(b, kClockFrames, 0x80);
        }
    }

    // Hit boxes, as 006B9C tests two of them: every object's by its picture (+28), 8 bytes each at 04AD3C: how wide, where
    // from the object, how high, where. +69 (u8): bit 0 = it does not hurt a player, bit 1 = it cannot be hit,
    // bit 2 = it is there to be taken
    constexpr uint32_t kBoxes = 0x04AD3C, kBlows = 0x007D10, kObjectSize = 0x100, kView = 0x103004;
    constexpr uint32_t kEnemies = 0x101200, kFriendlyShots = 0x102600;
    constexpr int kEnemyCount = 10;
    constexpr uint32_t kTouchPc = 0x007B50; // an enemy or what it threw (A6) is tested against the players
    constexpr uint32_t kBlowPc = 0x007C96;  // an enemy's blow (A6's, its kind at +75) against one of them
    constexpr uint32_t kHitPc = 0x007BDA;   // a player's blow, shot or bomb (A6) against the enemies

    HitBox BoxOf(const Board &b, uint32_t object, uint32_t box, bool turned, HitBox::Kind kind) {
        const auto rom = [&](uint32_t at) { return static_cast<int16_t>(b.program[at] << 8 | b.program[at + 1]); };
        const int wide = rom(box), high = rom(box + 4), across = turned ? -(rom(box + 2) + wide) : rom(box + 2);
        const int x = static_cast<int16_t>(Word(b, object + 6) - Word(b, kView)) + across;
        const int y = static_cast<int16_t>(Word(b, object + 8) - Word(b, kView + 2)) + rom(box + 6);
        HitBox out{};
        out.x0 = static_cast<float>(x), out.x1 = static_cast<float>(x + wide);
        out.y0 = static_cast<float>(y), out.y1 = static_cast<float>(y + high);
        out.kind = kind;
        return out;
    }
    HitBox BodyOf(const Board &b, uint32_t object, HitBox::Kind kind) {
        return BoxOf(b, object, kBoxes + Word(b, object + 0x28) * 8u, false, kind);
    }
    bool Touch(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        const uint8_t how = Byte(b, c.a[6] + 0x69);
        if ((how & 1) == 0) {
            beat::Strike(b, c.a[6], BodyOf(b, c.a[6], how & 4 ? HitBox::Pickup : how & 2 ? HitBox::ShotAttack : HitBox::Body));
        }
        return false;
    }
    bool Blow(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        beat::Strike(b, c.a[6], BoxOf(b, c.a[6], kBlows + Byte(b, c.a[6] + 0x75) * 8u, Byte(b, c.a[6] + 0x5E) != 0, HitBox::Attack));
        return false;
    }
    bool Hit(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        beat::Strike(b, c.a[6], BodyOf(b, c.a[6], (c.a[6] & 0xFFFFFF) >= kFriendlyShots ? HitBox::ShotAttack : HitBox::Attack));
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (CurrentStage(b) < 0) {
            return;
        }
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = kPlayers[side];
            if (Byte(b, player + 0x62) == 1 && Byte(b, player + 0x67) == 0 && Word(b, player + 0xC2) == 0) {
                HitBox one = BodyOf(b, player, HitBox::Hurt);
                one.owner = static_cast<uint8_t>(side);
                out.push_back(one);
            }
        }
        for (int i = 0; i < kEnemyCount; i++) {
            const uint32_t enemy = kEnemies + static_cast<uint32_t>(i) * kObjectSize;
            if (Byte(b, enemy + 0x62) != 0 && (Byte(b, enemy + 0x69) & 3) == 1) { // (one that hurts too: Touch)
                out.push_back(BodyOf(b, enemy, HitBox::Hurt));
            }
        }
        beat::AddStrikes(b, out);
    }

    // A coin, Start, and Start through the opening and How to play; score attack is player 1's from Start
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
        constexpr int kAreasOf[4] = {3, 2, 4, 6};
        for (int stage = 0; stage < 4; stage++) {
            for (int area = 1; area <= kAreasOf[stage]; area++) {
                f.stages.push_back("Stage " + std::to_string(stage + 1) + ", area " + std::to_string(area));
            }
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "begin game", Begin);
                AddHook(kTouchPc, "touch tested", Touch);
                AddHook(kBlowPc, "blow tested", Blow);
                AddHook(kHitPc, "hit tested", Hit);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kPlayers[0] + 0xF0)) : 0; };
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Body | 1u << HitBox::ShotAttack | 1u << HitBox::Pickup;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4C4C, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
