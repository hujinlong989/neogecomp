// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Bomberman (1997, Hudson Soft): facts for the run-and-gun toolkit (runtime/runngun.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
// Work RAM base (a5) is 108000. Everything is an object of 80 bytes from 100000, its routine first (DB4 = it is going):
//   +0A, +0E  (words) its place across and up (up is more)
//   +42       (long) its box: four words, how far it goes right, left, up and down from there
//   A bomber's: +46 flags (8000 in play, 4000 dying, 2000 through the exit), +54 a clock and +5F bit 7 while it cannot be
//   hurt, +58 the lives after this one, +59..5B the score (BCD, the low digits first), +70 how far its blasts go,
//   +72, +74 the bombs it can lay now and at most
//   The game's: +60 the world, +61 the round in it (7 = the boss), +62 a battle, not the story
//   The clock's: +7D frames, +7E (word, BCD) minutes and seconds
//   10449E, 1044A2   the two bombers; 1044AE the game; 1044B2 the clock
//   1078D2, 1078D6   where the field begins across and up
//   108066           (looked up 6 below a place) the field's squares, a column of 20 words each: the low byte = a blast is on it
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::FromBcd;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    constexpr uint32_t kObjects = 0x100000, kObjectSize = 0x80, kObjectCount = 0x80;
    constexpr uint32_t kBombers = 0x10449E, kGame = 0x1044AE, kClock = 0x1044B2;
    constexpr uint32_t kFieldX = 0x1078D2, kFieldY = 0x1078D6, kField = 0x108066;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kPlaying = 0x0076FA; // (the game's routine while a round is played)
    constexpr int kTop = 16;                // (the picture begins 16 lines below the game's 0)
    constexpr uint64_t kBooted = 300;
    constexpr uint32_t kBeginPc = 0x007090; // a game about to begin: its world and round

    // The rounds of the story's worlds: the first two are shorter, and each world's boss is its round 7
    struct Place {
        uint8_t world, round;
    };
    constexpr Place kPlaces[] = {{0, 0}, {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 7}, {1, 0}, {1, 1}, {1, 2}, {1, 3},
                                 {1, 4}, {1, 5}, {1, 7}, {2, 0}, {2, 1}, {2, 2}, {2, 3}, {2, 4}, {2, 5}, {2, 6},
                                 {2, 7}, {3, 0}, {3, 1}, {3, 2}, {3, 3}, {3, 4}, {3, 5}, {3, 6}, {3, 7}, {4, 0},
                                 {4, 1}, {4, 2}, {4, 3}, {4, 4}, {4, 5}, {4, 6}, {4, 7}};
    constexpr int kStages = static_cast<int>(sizeof kPlaces / sizeof kPlaces[0]);

    uint32_t Object(const Board &b, uint32_t pointer) {
        const uint32_t object = Long(b, pointer);
        return object >= kObjects && object < kObjects + kObjectSize * kObjectCount ? object : 0;
    }
    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool InStage(const Board &b) {
        const uint32_t game = Object(b, kGame);
        return InGame(b) && game && Long(b, game) == kPlaying && Byte(b, game + 0x62) == 0;
    }
    int CurrentStage(const Board &b) {
        const uint32_t game = InStage(b) ? Object(b, kGame) : 0;
        for (int n = 0; game && n < kStages; n++) {
            if (kPlaces[n].world == Byte(b, game + 0x60) && kPlaces[n].round == Byte(b, game + 0x61)) {
                return n;
            }
        }
        return -1;
    }

    // The story's first round: the one chosen
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage >= 0 && stage < kStages && InGame(b) && Byte(b, c.a[4] + 0x62) == 0 && Byte(b, c.a[4] + 0x60) == 0 &&
            Byte(b, c.a[4] + 0x61) == 0) {
            SetByte(b, c.a[4] + 0x60, kPlaces[stage].world);
            SetByte(b, c.a[4] + 0x61, kPlaces[stage].round);
        }
        return false;
    }

    // A bomber in play, not dying nor gone through the exit
    uint32_t Bomber(const Board &b, uint32_t side) {
        const uint32_t bomber = InStage(b) ? Object(b, kBombers + side * 4) : 0;
        return bomber && (Word(b, bomber + 0x46) & 0xE000) == 0x8000 ? bomber : 0;
    }
    void Invincible(Board &b, bool on) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t bomber = on ? Bomber(b, side) : 0;
            if (bomber && Word(b, bomber + 0x54) < 0x10) {
                SetByte(b, bomber + 0x5F, Byte(b, bomber + 0x5F) | 0x80);
                SetWord(b, bomber + 0x54, 0x10);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t bomber = Bomber(b, side);
            if (bomber && Byte(b, bomber + 0x58) < 2) {
                SetByte(b, bomber + 0x58, 2);
            }
        }
    }
    void InfiniteBombs(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t bomber = Bomber(b, side);
            if (bomber) {
                SetWord(b, bomber + 0x72, Word(b, bomber + 0x74));
            }
        }
    }
    void InfiniteTime(Board &b) {
        const uint32_t clock = InStage(b) ? Object(b, kClock) : 0;
        if (clock && Byte(b, clock + 0x7D) < 0x40) {
            SetByte(b, clock + 0x7D, 0);
        }
    }

    int RomWord(const Board &b, uint32_t address) {
        return address + 1 < b.program.size() ? static_cast<int16_t>(b.program[address] << 8 | b.program[address + 1]) : 0;
    }
    void Add(std::vector<HitBox> &out, int left, int up, int right, int down, HitBox::Kind kind) {
        if (left < right && up < down && right > 0 && left < 320 && down > 0 && up < 224) {
            out.push_back({static_cast<float>(left), static_cast<float>(up), static_cast<float>(right), static_cast<float>(down), kind, 2});
        }
    }
    // What an object is, by where its routine lies: the bombs, the panels to pick up, then the enemies to the last boss
    bool Kind(uint32_t routine, HitBox::Kind &kind) {
        kind = routine < 0x030000 ? HitBox::Shot : routine < 0x038000 ? HitBox::Pickup : HitBox::Body;
        return (routine >= 0x02A000 && routine < 0x02D800) || (routine >= 0x032000 && routine < 0x037000) ||
               (routine >= 0x03C000 && routine < 0x060000);
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        for (int column = 0; column < 0x20; column++) {
            for (int row = 0; row < 0x20; row++) {
                if (Word(b, kField + static_cast<uint32_t>(column * 0x40 + row * 2)) & 0xFF) {
                    const int x = SWord(b, kFieldX) + column * 16, y = row * 16 - SWord(b, kFieldY) + 6 - kTop;
                    Add(out, x, y, x + 16, y + 16, HitBox::Bullet);
                }
            }
        }
        const uint32_t own[2] = {Object(b, kBombers), Object(b, kBombers + 4)};
        for (uint32_t n = 0; n < kObjectCount; n++) {
            const uint32_t object = kObjects + n * kObjectSize, box = Long(b, object + 0x42);
            HitBox::Kind kind = HitBox::Ship;
            const bool bomber = object == own[0] || object == own[1];
            if (box < 0x60000 || box >= 0x70000 || (bomber && object != Bomber(b, object == own[0] ? 0 : 1)) ||
                (!bomber && !Kind(Long(b, object), kind))) {
                continue;
            }
            const int x = SWord(b, object + 0x0A), y = -SWord(b, object + 0x0E) - kTop;
            Add(out, x - RomWord(b, box + 2), y - RomWord(b, box + 4), x + RomWord(b, box), y + RomWord(b, box + 6),
                kind);
        }
    }

    // A coin, Start, and A through how to play and the choice of the story; score attack is player 1's from Start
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
        for (const Place &place : kPlaces) {
            f.stages.push_back(std::to_string(place.world + 1) + (place.round == 7 ? " boss" : "-" + std::to_string(place.round + 1)));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "begin", Begin);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteLives = InfiniteLives;
        f.infiniteBombs = InfiniteBombs;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) {
            const uint32_t bomber = InGame(b) ? Object(b, kBombers) : 0;
            return bomber ? FromBcd(static_cast<uint32_t>(Byte(b, bomber + 0x5B) << 16 | Byte(b, bomber + 0x5A) << 8 | Byte(b, bomber + 0x59))) : 0;
        };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Pickup);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5304, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
