// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Spin Master (1993, Data East): facts for the run-and-gun toolkit (runtime/runngun.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x105004, 0x10502C   : the players: +08 (u32) score, BCD; +10 (u16) lives after this one
//   0x105F54 + n * 0xC0  : 90 objects, the first two the players', the first 18 theirs in all: +00 (u16) which, 0 = none;
//                          +0A bit 8 = mirrored; +0E (u16) strength, 0100 a hit; +10 bit 0 = can touch; +18, +1C (u16) X
//                          and Y in the stage; +40 (u16) frames it cannot be hurt for; +50 (u32) its boxes; +68 (u16) bombs
//   0x10CF64, 0x10CF68 (u16) : where in the stage the screen is
//   0x10D01E (u16)       : the scene, times 4
//   0x10D036 (u8)        : bits 6 and 7 = the scene is not being played (the map, a scene fading in or out)
//
// A list of boxes (0x002CC6) is how many less one, then ten bytes each: half the width, the middle's X from the object's, half
// the height, the middle's Y, and what kind it is. A table (0x002D8C) says what each kind does to each other: bit 15 hurts
// the players' side's, bit 7 the other side's.
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    constexpr uint32_t kPlayers[2] = {0x105004, 0x10502C}, kObjects = 0x105F54, kObjectSize = 0xC0;
    constexpr uint32_t kScreenX = 0x10CF64, kScreenY = 0x10CF68, kScene = 0x10D01E, kFades = 0x10D036;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6, kStrengthSetting = 0x1000B4;
    constexpr uint32_t kObjectCount = 90, kOwnCount = 18;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 12, kTopLine = 16; // (the picture begins 16 lines down in the 256 the game counts)

    constexpr uint32_t kBeginPc = 0x003BAA; // a scene about to be set up
    constexpr uint32_t kKinds = 0x002D8C;   // what each kind of box does to each other
    constexpr uint32_t kBodyKind = 2;       // a player's body

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool InStage(const Board &b) {
        return InGame(b) && (Byte(b, kFades) & 0xC0) == 0 && Word(b, kScene) / 4 < kStages;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Word(b, kScene) / 4 : -1;
    }

    // The first scene of a new game: the chosen one (0 is only ever the first's number)
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Word(b, kScene) == 0) {
            SetWord(b, kScene, static_cast<uint16_t>(stage * 4));
        }
        return false;
    }

    // Player `side`'s object while it plays
    uint32_t Player(const Board &b, uint32_t side) {
        const uint32_t object = kObjects + side * kObjectSize;
        return InStage(b) && Byte(b, kBiosPlayers + side) == 1 && Word(b, object) != 0 && SWord(b, kPlayers[side] + 0x10) >= 0 ? object : 0;
    }
    void Invincible(Board &b, bool on) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (on && player && Word(b, player + 0x40) < 3) {
                SetWord(b, player + 0x40, 3);
            }
        }
    }
    void InfiniteHealth(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Word(b, player + 0x0E) > 0 && Word(b, player + 0x0E) < Word(b, kStrengthSetting)) {
                SetWord(b, player + 0x0E, Word(b, kStrengthSetting));
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (Player(b, side) && Word(b, kPlayers[side] + 0x10) < 2) {
                SetWord(b, kPlayers[side] + 0x10, 2);
            }
        }
    }
    void InfiniteBombs(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Word(b, player + 0x68) < 2) {
                SetWord(b, player + 0x68, 2);
            }
        }
    }

    int RomWord(const Board &b, uint32_t at) {
        return at + 1 < b.program.size() ? static_cast<int16_t>(b.program[at] << 8 | b.program[at + 1]) : 0;
    }
    // What a box of kind `other` and one of the players' side's kind `own` do to each other
    int Between(const Board &b, uint32_t own, uint32_t other) {
        return RomWord(b, kKinds + static_cast<uint32_t>(RomWord(b, kKinds + own)) + other);
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        uint32_t blows[8]; // (the kinds of box the players' side strikes with now)
        int blowCount = 0;
        for (uint32_t n = 0; n < kObjectCount; n++) {
            const uint32_t object = kObjects + n * kObjectSize, boxes = Long(b, object + 0x50);
            if (Word(b, object) == 0 || (Byte(b, object + 0x11) & 1) == 0 || boxes < 0x1000 || boxes >= b.program.size()) {
                continue;
            }
            const int last = RomWord(b, boxes), x = SWord(b, object + 0x18) - SWord(b, kScreenX), y = SWord(b, object + 0x1C) - SWord(b, kScreenY) - kTopLine;
            const bool mirrored = (Byte(b, object + 0x0B) & 1) != 0;
            for (int i = 0; i <= last && i < 8; i++) {
                const uint32_t box = boxes + 2 + static_cast<uint32_t>(i) * 10, kind = b.program[box + 9];
                const int wide = RomWord(b, box), high = RomWord(b, box + 4);
                const int midX = x + (mirrored ? -RomWord(b, box + 2) : RomWord(b, box + 2)), midY = y + RomWord(b, box + 6);
                HitBox::Kind shown;
                if (n < kOwnCount) {
                    if (n < 2 && kind == kBodyKind && Word(b, object + 0x40) != 0 && !runngun::Protected(b)) {
                        continue;
                    }
                    shown = n < 2 && kind == kBodyKind ? HitBox::Ship : HitBox::Shot;
                    if (shown == HitBox::Shot && blowCount < 8) {
                        blows[blowCount++] = kind;
                    }
                } else {
                    const bool harms = (Between(b, kBodyKind, kind) & 0x8000) != 0;
                    bool hit = (Between(b, 8, kind) & 0x80) != 0 || (Between(b, 22, kind) & 0x80) != 0;
                    for (int k = 0; k < blowCount; k++) {
                        hit = hit || (Between(b, blows[k], kind) & 0x80) != 0;
                    }
                    if (!harms && !hit && Between(b, kBodyKind, kind) == 0) {
                        continue;
                    }
                    shown = hit ? HitBox::Body : harms ? HitBox::Bullet : HitBox::Pickup;
                }
                if (wide <= 0 || high <= 0 || midX + wide < 0 || midX - wide > 320 || midY + high < 0 || midY - high > 224) {
                    continue;
                }
                HitBox made{static_cast<float>(midX - wide), static_cast<float>(midY - high), static_cast<float>(midX + wide), static_cast<float>(midY + high), shown, 2};
                made.owner = static_cast<uint8_t>(n < kOwnCount ? (n < 2 ? n : 0) : 2);
                out.push_back(made);
            }
        }
    }

    // A coin, Start, and A through How to play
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
            f.stages.push_back("Stage " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "begin scene", Begin);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteBombs = InfiniteBombs;
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, kPlayers[0] + 8)) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Bullet) | (1u << HitBox::Shot) | (1u << HitBox::Pickup);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xB033, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
