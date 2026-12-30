// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Magician Lord (1990, Alpha Denshi): its facts for the action games' toolkit (runtime/runngun.h): a training mode that
// begins at any stage, hit boxes, a score attack and the cheats.
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100C04 (u8)        : what the game does now: 0 begins a life, 1 plays it, 3 and on before and between games
//   0x100C05 (u8)        : the stage, 0 to 7
//   0x100C63 (u8)        : the difficulty, whose health is in the table at 014D5E
//   0x100CA0, 0x100CA4   : the players' scores (u32, BCD, in tens)
//   0x103820 (u8)        : bit 0 player 1 plays, bit 1 player 2; bit 7: the turn is player 2's
//   0x103B00, 0x103C00   : the two players: +0 (u8) lives to spare, +7 (u8) health, +9 (u8) frames for which nothing harms
//                          it (00D3E2; it blinks on the odd ones)
//   0x104000, 0x80 each  : the objects, the player's first, then its shots, and from 0x104A00 on 59 of the enemies' and the
//                          things to take: +0 up, +2 across (u16), in 128ths of a pixel; +8 (u16) its picture; +21 bit 7: it
//                          faces the other way; +22, +24 the middle it is scaled about; +26, +27 (u8) its scale, FF whole;
//                          +28 (u8) not 0: it is there
// Its boxes (00948A): the picture's list, from the table at 03F4FC: the box around it all, then one after another to a 0,
// each down from +0, its height, across from +4, its width (none: the first is the one tested); before the list a word for each,
// from its end back: bit 1 it harms, bit 2 or 3 it
// can be shot, bit 5 a thing to take (02E894). The player and its shots are tested by the box around them.
#include "../../../runtime/native68k.h"
#include "../../../runtime/places.h"
#include "../../../runtime/screens.h"
#include "../../../runtime/runngun.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::Word;

    constexpr uint32_t kMode = 0x100C04, kStage = 0x100C05, kLevel = 0x100C63, kScores = 0x100CA0, kTurn = 0x103820;
    constexpr uint32_t kPlayers[2] = {At(0x103B00), At(0x103C00)}, kHealth = 0x07, kSafe = 0x09;
    constexpr uint32_t kObjects = 0x104000, kObjectSize = 0x80, kShots = 0x104100, kEnemies = 0x104A00, kEnemyCount = 59;
    constexpr uint32_t kHealthTable = At(0x014D5E), kBoxTable = At(0x03F4FC);
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint8_t kPlaying = 1;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 8;

    constexpr uint32_t kNewGamePc = At(0x00C07A); // a new game's stage read: the first shows How to play before it

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        return InGame(b) && Byte(b, kMode) == kPlaying && Byte(b, kStage) < kStages ? Byte(b, kStage) : -1;
    }
    bool InStage(const Board &b) {
        return CurrentStage(b) >= 0;
    }
    int Turn(const Board &b) {
        return Byte(b, kTurn) >> 7;
    }

    // Start at stage: a new game's stage, 0, is the chosen one (the game skips its How to play then)
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Byte(b, kStage) == 0) {
            SetByte(b, kStage, static_cast<uint8_t>(stage));
        }
        return false;
    }

    // (kept at 3, which the game counts down to 2 every frame: it blinks on the odd ones)
    void Invincible(Board &b, bool on) {
        const uint32_t player = kPlayers[Turn(b)];
        if (on && InStage(b) && Byte(b, player + kHealth) > 0 && Byte(b, player + kSafe) < 3) {
            SetByte(b, player + kSafe, 3);
        }
    }
    void InfiniteHealth(Board &b) {
        const uint32_t player = kPlayers[Turn(b)];
        const uint8_t full = b.program[kHealthTable + Byte(b, kLevel)];
        if (InStage(b) && Byte(b, player + kHealth) > 0 && Byte(b, player + kHealth) < full) {
            SetByte(b, player + kHealth, full);
        }
    }
    void InfiniteLives(Board &b) {
        const uint32_t player = kPlayers[Turn(b)];
        if (InStage(b) && Byte(b, player) < 2) {
            SetByte(b, player, 2);
        }
    }

    int RomWord(const Board &b, uint32_t at) {
        return at + 1 < b.program.size() ? static_cast<int16_t>(b.program[at] << 8 | b.program[at + 1]) : 0;
    }
    uint32_t RomLong(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(RomWord(b, at) & 0xFFFF) << 16 | static_cast<uint32_t>(RomWord(b, at + 2) & 0xFFFF);
    }

    // One box of a picture's list, as the game places it for the object at `object`
    HitBox Place(const Board &b, uint32_t object, uint32_t box, HitBox::Kind kind, int owner) {
        const int up = Word(b, object), across = Word(b, object + 2);
        const int middleX = static_cast<int16_t>(Word(b, object + 0x22)), middleY = static_cast<int16_t>(Word(b, object + 0x24));
        const int scaleX = Byte(b, object + 0x26) + 1, scaleY = Byte(b, object + 0x27) + 1;
        const bool flipped = (Byte(b, object + 0x21) & 0x80) != 0;
        const auto x = [&](int at) {
            const int from = ((at - middleX) * scaleX >> 8);
            return static_cast<float>(across + middleX + (flipped ? -from : from)) / 128;
        };
        const auto y = [&](int at) { return 224 - static_cast<float>(up - middleY - ((at - middleY) * scaleY >> 8)) / 128; };
        const int top = RomWord(b, box), height = RomWord(b, box + 2), left = RomWord(b, box + 4), width = RomWord(b, box + 6);
        const float x0 = x(left), x1 = x(left + width);
        HitBox made{x0 < x1 ? x0 : x1, y(top), x0 < x1 ? x1 : x0, y(top + height), kind, 2};
        made.owner = static_cast<uint8_t>(owner);
        return made;
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const auto list = [&](uint32_t object) { return RomLong(b, kBoxTable + Word(b, object + 8)); };
        const int turn = Turn(b);
        const uint8_t safe = Byte(b, kPlayers[turn] + kSafe);
        if (Byte(b, kObjects + 0x28) != 0 && Word(b, kObjects + 8) != 0 && (safe == 0 || runngun::Protected(b))) {
            out.push_back(Place(b, kObjects, list(kObjects), HitBox::Ship, turn));
        }
        for (uint32_t shot = kShots; shot < kEnemies; shot += kObjectSize) {
            if (Byte(b, shot + 0x28) != 0 && Word(b, shot + 8) != 0) {
                out.push_back(Place(b, shot, list(shot), HitBox::Shot, turn));
            }
        }
        for (uint32_t n = 0; n < kEnemyCount; n++) {
            const uint32_t enemy = kEnemies + n * kObjectSize;
            if (Byte(b, enemy + 0x28) == 0 || Word(b, enemy + 8) == 0) {
                continue;
            }
            const uint32_t boxes = list(enemy);
            const auto add = [&](int i) {
                const int flags = RomWord(b, boxes - (static_cast<uint32_t>(i) + 1) * 2);
                if ((flags & 0x2E) != 0) {
                    const HitBox::Kind kind = (flags & 0x20) != 0 ? HitBox::Pickup : (flags & 0x0C) != 0 ? HitBox::Body : HitBox::Bullet;
                    out.push_back(Place(b, enemy, boxes + static_cast<uint32_t>(i) * 8, kind, 2));
                }
            };
            if (RomWord(b, boxes + 8) == 0) {
                add(0);
            }
            for (int i = 1; i < 16 && RomWord(b, boxes + static_cast<uint32_t>(i) * 8) != 0; i++) {
                add(i);
            }
        }
    }

    // Widescreen: the planes' columns past the board's edges, from their screens
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { screens::Place(*static_cast<Board *>(board), 0x100000, 3); };
        b.video.beforeSceneOf = &b;
        return true;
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
                AddHook(kNewGamePc, "new game", NewGame);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, kScores)) * 10 : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Bullet) | (1u << HitBox::Shot) | (1u << HitBox::Pickup);
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        // (0F ends the music, FF everything; C0 up are sounds)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x04, 0x20, 0x0F, 0};
        g.soundtrack.stopAllCmd = 0xFF;
        g.soundtrack.noopCmd = 0xFE;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
