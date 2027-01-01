// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Blue's Journey (1990, Alpha Denshi): its facts for the action games' toolkit (runtime/runngun.h): a training mode that
// begins at any scene, hit boxes, a score attack and the cheats.
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x103004 (u8)        : what the game does now: 1 plays a scene
//   0x103005 (u8)        : the scene
//   0x1030A0, 0x1030A4   : the players' scores (u32, BCD)
//   0x106904 (u32)       : the scene's clock, 48 to a second; 0x103063 (u8) the difficulty, which shortens it
//   0x107000, 0x107400   : the two players: +00 (u8) lives to spare, +09 (u8) frames for which nothing harms it, +11 (u8)
//                          hearts, +20 (u8) hearts it begins with, +F0 (u8) its scene
//   0x104000, 0x80 each  : the objects, laid out as Magician Lord's: the two players, their shots from 0x104100, from
//                          0x104480 on 59 of the enemies' and the things to take
// Its boxes: a picture's list, from the table at 064772, and before the list a word of flags for each from its end back.
#include "../../../runtime/native68k.h"
#include "../../../runtime/screens.h"
#include "../../../runtime/runngun.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::Word;

    constexpr uint32_t kMode = 0x103004, kScene = 0x103005, kLevel = 0x103063, kScores = 0x1030A0, kClock = 0x106904;
    constexpr uint32_t kPlayers = 0x107000, kPlayerSize = 0x400, kSafe = 0x09, kHearts = 0x11, kHeartsFull = 0x20, kItsScene = 0xF0;
    constexpr uint32_t kObjects = 0x104000, kObjectSize = 0x80, kShots = 0x104100, kEnemies = 0x104480, kEnemyCount = 59;
    constexpr uint32_t kClockTable = 0x015376, kBoxTable = 0x064772;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint8_t kPlaying = 1, kLast = 0x20; // (from 20 on, the scenes after the last)
    constexpr uint64_t kBooted = 300;

    // The scenes to begin at (0C is How to play's; 0D-0F and 14-17 hold nothing)
    constexpr uint8_t kScenes[] = {0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F};
    constexpr int kStages = static_cast<int>(sizeof kScenes);

    constexpr uint32_t kNewGamePc = 0x011384; // each player's scene in a new game is set

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        if (!InGame(b) || Byte(b, kMode) != kPlaying) {
            return -1;
        }
        for (int i = 0; i < kStages; i++) {
            if (kScenes[i] == Byte(b, kScene)) {
                return i;
            }
        }
        return -1;
    }
    bool InStage(const Board &b) {
        return InGame(b) && Byte(b, kMode) == kPlaying && Byte(b, kScene) < kLast;
    }
    uint32_t Player(const Board &b, int side) {
        return InStage(b) && Byte(b, kBiosPlayers + static_cast<uint32_t>(side)) == 1 ? kPlayers + static_cast<uint32_t>(side) * kPlayerSize : 0;
    }

    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b)) {
            SetByte(b, kPlayers + kItsScene, kScenes[stage]);
            SetByte(b, kPlayers + kPlayerSize + kItsScene, kScenes[stage]);
        }
        return false;
    }

    // (counted down every frame: it blinks on the way)
    void Invincible(Board &b, bool on) {
        for (int side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (on && player && Byte(b, player + kHearts) > 0 && Byte(b, player + kSafe) < 3) {
                SetByte(b, player + kSafe, 3);
            }
        }
    }
    void InfiniteHealth(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Byte(b, player + kHearts) > 0 && Byte(b, player + kHearts) < Byte(b, player + kHeartsFull)) {
                SetByte(b, player + kHearts, Byte(b, player + kHeartsFull));
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Byte(b, player) < 2) {
                SetByte(b, player, 2);
            }
        }
    }

    int RomWord(const Board &b, uint32_t at) {
        return at + 1 < b.program.size() ? static_cast<int16_t>(b.program[at] << 8 | b.program[at + 1]) : 0;
    }
    uint32_t RomLong(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(RomWord(b, at) & 0xFFFF) << 16 | static_cast<uint32_t>(RomWord(b, at + 2) & 0xFFFF);
    }

    void InfiniteTime(Board &b) {
        const uint32_t full = RomLong(b, kClockTable + 4u * (Byte(b, kScene) & 0x1F)) - Byte(b, kLevel) * 0x3C0u;
        if (InStage(b) && Long(b, kClock) != 0 && Long(b, kClock) < full) {
            SetWord(b, kClock, static_cast<uint16_t>(full >> 16));
            SetWord(b, kClock + 2, static_cast<uint16_t>(full));
        }
    }

    // One box of a picture's list, as the game places it for the object at `object`
    HitBox Place(const Board &b, uint32_t object, uint32_t box, HitBox::Kind kind, int owner) {
        const int up = Word(b, object), across = Word(b, object + 2);
        const int middleX = static_cast<int16_t>(Word(b, object + 0x22)), middleY = static_cast<int16_t>(Word(b, object + 0x24));
        const int scaleX = Byte(b, object + 0x26) + 1, scaleY = Byte(b, object + 0x27) + 1;
        const bool flipped = (Byte(b, object + 0x21) & 0x80) != 0;
        const auto x = [&](int at) {
            const int from = ((at - middleX) * scaleX >> 8);
            return static_cast<float>(across + middleX + (flipped ? -from : from)) / 128 - 128;
        };
        const auto y = [&](int at) { return 352 - static_cast<float>(up - middleY - ((at - middleY) * scaleY >> 8)) / 128; };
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
        for (int side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side), object = kObjects + static_cast<uint32_t>(side) * kObjectSize;
            if (player && Byte(b, object + 0x28) != 0 && Word(b, object + 8) != 0 && (Byte(b, player + kSafe) == 0 || runngun::Protected(b))) {
                out.push_back(Place(b, object, list(object), HitBox::Ship, side));
            }
        }
        for (uint32_t shot = kShots; shot < kEnemies; shot += kObjectSize) {
            if (Byte(b, shot + 0x28) != 0 && Word(b, shot + 8) != 0) {
                out.push_back(Place(b, shot, list(shot), HitBox::Shot, 0));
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
                if ((flags & 0x0F00) != 0) {
                    const HitBox::Kind kind = (flags & 0x0800) != 0 ? HitBox::Pickup : (flags & 0x0500) != 0 ? HitBox::Body : HitBox::Bullet;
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
        b.video.beforeScene = [](void *board) { screens::Place(*static_cast<Board *>(board), 0x100000, 3, screens::Same::Marked); };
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
            f.stages.push_back("Scene " + std::to_string(i));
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
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, kScores)) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Bullet) | (1u << HitBox::Shot) | (1u << HitBox::Pickup);
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        // (FE does nothing, FF ends everything)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x04, 0x24, 0xFF, 0}; // (24 to 3F: effects)
        g.soundtrack.effects = 1u << (0x18 - 0x04); // (one more)
        g.soundtrack.noopCmd = 0xFE;
        g.soundtrack.fadeOutCmd = 0xF8;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
