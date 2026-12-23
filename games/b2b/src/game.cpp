// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Bang Bang Busters (made in 2000, released in 2010): facts for the action games' toolkit (runtime/runngun.h).
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x10675E (u16) : the room played: 40-43 how to play, and the 39 of a game in the order of the table at 003128 (each
//                    entry points to the room's number). A game walks that table with a6, from 000D04
//   0x107A5D (u8)  : 1 while a room is played; 0x1068DA (u16) : its clock, BCD, from 100: at 0 a saucer comes
//   0x1068E4, 0x106944 : the players: +00 the first of its sprites, +09 bit 7 it has been hurt, +22 (u16) its hearts, +40 its
//                    lives, the one played among them, +41 frames for which nothing harms it
//   0x105D24, 28 (u32) : the scores, BCD
//   0x10616C, 0x106464 (u16 each) : where each sprite is, down (from 496, downwards) and across, as the board takes them
//   Whether two things touch is asked at 00DF16: sprite d0 with the boxes at a2, sprite d1 with those at a3 (top, bottom,
//   left, right in pixels, then the next box, or a negative word); who asks is known by where it returns to.
//   00DFD2 is the same for the enemies (their +0A bits 0 and 2: thrown by a player; +24 the kind, from 2B a big one)
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

#include <array>
#include <string>

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::Word;

    constexpr uint32_t kRoom = 0x10675E, kInRoom = 0x107A5D, kClock = 0x1068DA, kScore = 0x105D24;
    constexpr uint32_t kPlayers[] = {0x1068E4, 0x106944};
    constexpr uint32_t kMarks = 0x09, kState = 0x0A, kHearts = 0x22, kKind = 0x24, kLives = 0x40;
    constexpr uint32_t kDown = 0x10616C, kAcross = 0x106464;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kRooms = 0x003128;
    constexpr uint32_t kFirstPc = 0x000D04, kGoOnPc = 0x000D16, kShowPc = 0x0027E8; // a game's first room, and what comes next
    constexpr uint32_t kTouchPc = 0x00DF16;                                         // do these two touch?
    constexpr uint32_t kTouchEnemyPc = 0x00DFD2;                                    // ... for the enemies
    constexpr uint32_t kTurn1Pc = 0x004C80, kTurn2Pc = 0x004C8A, kTurn3Pc = 0x004C8E;                 // a player's turn: has it been hurt?
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 39;
    constexpr uint32_t kRope = 0xFFFC, kItem = 0xFFFD; // (what the first of a pair says of those that do no harm)

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    uint32_t Program(const Board &b, uint32_t at) {
        return at + 4 <= b.program.size() ? static_cast<uint32_t>(b.program[at]) << 24 | static_cast<uint32_t>(b.program[at + 1]) << 16 |
                                                static_cast<uint32_t>(b.program[at + 2]) << 8 | b.program[at + 3]
                                          : 0;
    }
    uint16_t RoomOf(const Board &b, int stage) {
        return static_cast<uint16_t>(Program(b, Program(b, kRooms + 4 * static_cast<uint32_t>(stage))) >> 16);
    }
    int CurrentStage(const Board &b) {
        if (InGame(b) && Byte(b, kInRoom) == 1) {
            for (int stage = 0; stage < kStages; stage++) {
                if (RoomOf(b, stage) == Word(b, kRoom)) {
                    return stage;
                }
            }
        }
        return -1;
    }
    bool InStage(const Board &b) {
        return CurrentStage(b) >= 0;
    }
    bool Alive(const Board &b, uint32_t side) {
        return Byte(b, kBiosPlayers + side) == 1 && Byte(b, kPlayers[side] + kLives) != 0;
    }

    bool First(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage <= 0 || stage >= kStages || !InGame(b)) {
            return false;
        }
        c.a[6] = kRooms + 4 * static_cast<uint32_t>(stage);
        c.a[5] = Program(b, c.a[6]);
        SetWord(b, kRoom, RoomOf(b, stage));
        c.a[7] -= 4;
        SetWord(b, c.a[7], static_cast<uint16_t>(kGoOnPc >> 16));
        SetWord(b, c.a[7] + 2, static_cast<uint16_t>(kGoOnPc));
        c.pc = kShowPc;
        return true;
    }
    bool Turn(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (runngun::Protected(b) && InStage(b)) {
            SetByte(b, c.a[6] + kMarks, Byte(b, c.a[6] + kMarks) & 0x7F);
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (uint32_t side = 0; side < 2 && InStage(b); side++) {
            const uint32_t hearts = kPlayers[side] + kHearts;
            if (Alive(b, side) && Word(b, hearts) >= 1 && Word(b, hearts) < 4) {
                SetWord(b, hearts, 4);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2 && InStage(b); side++) {
            if (Alive(b, side) && Byte(b, kPlayers[side] + kLives) < 2) {
                SetByte(b, kPlayers[side] + kLives, 2);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (InStage(b) && Word(b, kClock) >= 1 && Word(b, kClock) < 0x99) {
            SetWord(b, kClock, 0x99);
        }
    }

    // The boxes asked about in the last frames, each as it was last (for the picture only: nothing of the game's)
    struct Look {
        uint64_t frame;
        uint32_t sprite;
        HitBox box;
    };
    std::array<Look, 64> s_looks{};
    constexpr uint64_t kLookLasts = 4;
    constexpr int kWide = 0x2F; // (a big enemy's box is turned round with it, about this)
    constexpr uint16_t kBig = 0x2B;

    void Keep(const Board &b, uint32_t sprite, uint32_t boxes, HitBox::Kind kind, uint8_t owner, bool turned = false) {
        const auto at = [&](uint32_t i) { return static_cast<int>(static_cast<int16_t>(Program(b, boxes + 2 * i) >> 16)); };
        const auto from = [&](uint32_t table, int least) {
            const int place = Word(b, table + 2 * sprite);
            return place < least ? place + 0x200 : place;
        };
        const int top = 496 - from(kDown, 0x64), across = from(kAcross, 0x190) - 0x200;
        const int left = across + (turned ? kWide - at(3) : at(2)), right = across + (turned ? kWide - at(2) : at(3));
        Look *place = &s_looks[0];
        for (Look &look : s_looks) {
            if (look.sprite == sprite && look.box.kind == kind) {
                place = &look;
                break;
            }
            if (look.frame < place->frame) {
                place = &look;
            }
        }
        *place = {b.frame, sprite,
                  HitBox{static_cast<float>(left), static_cast<float>(top + at(0)), static_cast<float>(right + 1),
                         static_cast<float>(top + at(1) + 1), kind}};
        place->box.owner = owner;
    }
    bool Touch(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const uint32_t first = c.d[0] & 0xFFFF, second = c.d[1] & 0xFFFF;
        if (first >= 0x180 || second >= 0x180 || !InStage(b)) {
            return false;
        }
        const uint8_t side = (c.a[6] & 0xFFFFFF) == kPlayers[1] ? 1 : 0;
        switch (Long(b, c.a[7] & 0xFFFFFF)) {
        case 0x00C928: // a player and what is about: enemies and their shots, but for a few that do no harm
            Keep(b, first, c.a[2], HitBox::Ship, side);
            if ((c.d[3] & 0xFFFF) != kRope && (c.d[3] & 0xFFFF) != kItem) {
                Keep(b, second, c.a[3], HitBox::Body, 2);
            }
            break;
        case 0x00CC60: // an item and a player
            Keep(b, first, c.a[2], HitBox::Pickup, 2);
            break;
        case 0x00D626: // what a player threw and an enemy
            Keep(b, first, c.a[2], HitBox::Shot, 0);
            break;
        case 0x01D1BE: // the bosses' shots and a player
        case 0x01D6FA:
        case 0x01DAB8:
        case 0x01DCDC:
        case 0x01E054:
        case 0x01E4FA:
        case 0x01E780:
        case 0x01EA04:
            Keep(b, first, c.a[2], HitBox::Bullet, 2);
            break;
        default:
            break;
        }
        return false;
    }
    // The same question, of an enemy (a6) and a player or what it threw, and of a player's bat and an enemy
    bool TouchEnemy(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const uint32_t first = c.d[0] & 0xFFFF, second = c.d[1] & 0xFFFF, back = Long(b, c.a[7] & 0xFFFFFF);
        if (first >= 0x180 || second >= 0x180 || !InStage(b)) {
            return false;
        }
        if (back == 0x00D744) {
            const bool thrown = (Byte(b, c.a[6] + kState) & 0x05) != 0;
            const bool turned = Word(b, c.a[1] + kKind) >= kBig && (Byte(b, c.a[6] + kMarks) & 0x02) != 0;
            Keep(b, first, c.a[2], thrown ? HitBox::Shot : HitBox::Body, thrown ? 0 : 2, turned);
        } else if (back == 0x00D3C4) {
            Keep(b, second, c.a[3], HitBox::Shot, second == 0x6B ? 0 : 1);
        }
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        for (const Look &look : s_looks) {
            if (InStage(b) && look.frame != 0 && look.frame <= b.frame && look.frame + kLookLasts > b.frame) {
                out.push_back(look.box);
            }
        }
    }

    // A coin, Start, and A through choosing who plays, how to play and the story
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
        // (five rooms each, and a boss after the first, the third, the fifth and the last)
        for (int world = 1; world <= 7; world++) {
            for (int room = 1; room <= 5; room++) {
                f.stages.push_back("Stage " + std::to_string(world) + "-" + std::to_string(room));
            }
            if (world % 2 == 1) {
                f.stages.push_back("Boss " + std::to_string(world / 2 + 1));
            }
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kFirstPc, "first room", First);
                AddHook(kTouchPc, "touch asked", Touch);
                AddHook(kTouchEnemyPc, "enemy's touch asked", TouchEnemy);
                AddHook(kTurn1Pc, "player's turn", Turn);
                AddHook(kTurn2Pc, "player's turn", Turn);
                AddHook(kTurn3Pc, "player's turn", Turn);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &, bool) {}; // (Turn, above, asks for itself)
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, kScore)) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Bullet) | (1u << HitBox::Shot) | (1u << HitBox::Pickup);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5014, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
