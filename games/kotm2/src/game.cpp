// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// King of the Monsters 2 (1992, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x10000E, 0x100012 (u32) : the players' scores, BCD
//   0x101006 (u16)       : what the game does now (11 is a game, from its first city's name to its end)
//   0x101014 (u16)       : how far the game is, as the step of a list (040892): each stage is its name, the monster's coming and
//                          the fight; after the second and the fifth there is a bonus round of three steps too, and the
//                          last stage's fight is followed by the ending (27)
//   0x10126A (u8)        : FF = player against player
//   0x1013B8, 0x1013B9 (u8) : lives, this one too
//   0x1013D2 (u8)        : seconds left, BCD (begins at 70)
//   0x1013DA, 0x1014DA   : the players' monsters: +00 (u8) FF = none yet; +08 (u16) how big it has grown, 0 to 3;
//                          +3C (u16) strength (04CE06: how much is full at each size)
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/ring.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kMode = 0x101006, kPart = 0x101014, kVersus = 0x10126A, kLives = 0x1013B8, kSeconds = 0x1013D2;
    constexpr uint32_t kScore = 0x10000E, kMonsters[2] = {0x1013DA, 0x1014DA}, kSize = 0x08, kStrength = 0x3C;
    constexpr uint32_t kFullStrengths = 0x04CE06;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kPlays = 11;
    constexpr uint8_t kLivesKept = 3, kSecondsFull = 0x70;
    constexpr uint64_t kBooted = 300;
    // The step each stage begins at, and the ending's
    constexpr uint16_t kParts[] = {0, 3, 9, 12, 15, 21, 24, 27};
    constexpr int kStages = 7;

    constexpr uint32_t kBeginPc = 0x002F50; // a new game about to begin, its first step just set

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        if (InGame(b) && Word(b, kMode) == kPlays && Byte(b, kVersus) == 0) {
            for (int i = 0; i < kStages; i++) {
                if (Word(b, kPart) >= kParts[i] && Word(b, kPart) < kParts[i + 1]) {
                    return i;
                }
            }
        }
        return -1;
    }

    // A new game begins at the chosen stage
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Byte(b, kVersus) == 0 && Word(b, kPart) == 0) {
            SetWord(b, kPart, kParts[stage]);
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t monster : kMonsters) {
            const uint32_t at = kFullStrengths + (Word(b, monster + kSize) & 3u) * 2;
            const uint16_t strength = Word(b, monster + kStrength), full = static_cast<uint16_t>(b.program[at] << 8 | b.program[at + 1]);
            if (CurrentStage(b) >= 0 && strength > 0 && strength < full) {
                SetWord(b, monster + kStrength, full);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (CurrentStage(b) >= 0 && Byte(b, kBiosPlayers + side) == 1 && Byte(b, kLives + side) < kLivesKept) {
                beat::SetByte(b, kLives + side, kLivesKept);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (CurrentStage(b) >= 0 && Byte(b, kSeconds) > 0 && Byte(b, kSeconds) < kSecondsFull) {
            beat::SetByte(b, kSeconds, kSecondsFull);
        }
    }

    // Hit boxes, as 00738E and 0076BC test two objects (80 bytes each: the first monster's parts, the second's, the others,
    // and the city's things), in three directions: +1C across, +20 deep, +24 up. +4E: its attack, +5A: its body, six words
    // each: left, right, near, far, down, up, turned over when +4A (u8) is not 0. +4B (u8): bits 0 to 3 = what its attack
    // is tested against, bit 7 = it is not to be hit; the attack is out while bit 5 of +16 is set (its picture's)
    constexpr uint32_t kObjects = 0x102DE4, kObjectSize = 0x80, kObjectCount = 80, kCameraX = 0x1080EC, kCameraY = 0x1080F0;
    constexpr uint32_t kAcross = 0x1C, kDeep = 0x20, kUp = 0x24, kTurned = 0x4A, kFlags = 0x4B, kAttackBox = 0x4E, kBodyBox = 0x5A;
    constexpr uint32_t kBlowPc = 0x006F68; // a part of a player's monster (A0) is tested against all it may hit
    constexpr uint32_t kHitPc = 0x0073E6;  // an object's attack (A0) is tested against one other
    HitBox BoxOf(const Board &b, uint32_t object, uint32_t box, HitBox::Kind kind) {
        const auto word = [&](uint32_t at) { return static_cast<int16_t>(Word(b, object + at)); };
        const int x = static_cast<int16_t>(Word(b, object + kAcross) - Word(b, kCameraX));
        const int y = 240 - static_cast<int16_t>(Word(b, object + kDeep) + Word(b, object + kUp) - Word(b, kCameraY));
        const bool turned = Byte(b, object + kTurned) != 0;
        HitBox out{};
        out.x0 = static_cast<float>(x + (turned ? -word(box + 2) : word(box)));
        out.x1 = static_cast<float>(x + (turned ? -word(box) : word(box + 2)) + 1);
        out.y0 = static_cast<float>(y - word(box + 10));
        out.y1 = static_cast<float>(y - word(box + 8) + 1);
        out.kind = kind;
        out.owner = Byte(b, object + 1) == 1 ? 0 : 1;
        return out;
    }
    bool IsMonster(const Board &b, uint32_t object) { // (a player's, or one of the others)
        return (Byte(b, object + 1) & 0x0B) != 0;
    }
    bool AttackOut(const Board &b, uint32_t object) {
        return (Byte(b, object + kFlags) & 0x0F) != 0 && (Byte(b, object + 0x16) & 0x20) != 0;
    }
    bool Blow(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        if (IsMonster(b, c.a[0]) && AttackOut(b, c.a[0])) {
            beat::Strike(b, c.a[0], BoxOf(b, c.a[0], kAttackBox, HitBox::Attack));
        }
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InGame(b) || Word(b, kMode) != kPlays) {
            return;
        }
        for (uint32_t i = 0; i < kObjectCount; i++) {
            const uint32_t one = kObjects + i * kObjectSize;
            if (Byte(b, one) == 0 || (Byte(b, one + 0x4C) & 0x80) != 0) { // (or it is off the picture)
                continue;
            }
            if (IsMonster(b, one)) {
                const uint32_t monster = beat::Long(b, one + 0x7C);
                if ((Byte(b, one + kFlags) & 0x80) == 0 && (Byte(b, one + 0x4C) & 0x0E) == 0 && (Byte(b, monster + 0x3F) & 0xF0) == 0) {
                    out.push_back(BoxOf(b, one, kBodyBox, HitBox::Hurt));
                }
            } else if (AttackOut(b, one)) {
                out.push_back(BoxOf(b, one, kAttackBox, HitBox::ShotAttack));
            } else if ((Byte(b, one + kFlags) & 0x80) == 0) {
                out.push_back(BoxOf(b, one, kBodyBox, HitBox::Touch));
            }
        }
        beat::AddStrikes(b, out);
    }

    // Widescreen: the ground is sprites 33-96, a column of tiles each, all there from the stage's beginning, and what is
    // behind it sprites 1-32
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        ring::AddLoaded(b, 1, 32);
        ring::AddLoaded(b, 33, 64);
    }
    bool Scenery(Board &b) {
        // (the ways down between two places are drawn for one screen only: the columns beside it have what an earlier screen
        // left there, if anything)
        const uint16_t *vram = b.video.s.vram;
        const auto shown = [&](int sprite) { return (vram[0x8200 + sprite] & 63) != 0; };
        const auto tiles = [&](int sprite) {
            int count = 0;
            for (int row = 0; row < 32; row++) {
                count += vram[sprite * 64 + row * 2] != 0;
            }
            return count;
        };
        int first = 33, last = 96;
        while (first <= last && !shown(first)) {
            first++;
        }
        while (last >= first && !shown(last)) {
            last--;
        }
        if (first > last) {
            return false;
        }
        const int beside = std::max(first > 33 ? tiles(first - 1) : 0, last < 96 ? tiles(last + 1) : 0);
        if (beside * 4 < tiles((first + last) / 2) * 3) {
            return false;
        }
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through the choice of game and of monster; score attack is player 1's from Start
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
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "new game", Begin);
                AddHook(kBlowPc, "blow tested", Blow);
                AddHook(kHitPc, "hit tested", Blow);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? beat::FromBcd(beat::Long(b, kScore)) : 0; };
        f.scenery = Scenery;
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::ShotAttack | 1u << HitBox::Touch;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6836, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
