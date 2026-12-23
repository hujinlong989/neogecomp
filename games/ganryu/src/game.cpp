// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ganryu (1999, Visco): its facts for the action games' toolkit (runtime/runngun.h): a training mode that begins at any
// stage or its boss, hit boxes, a score attack and the cheats.
//
// Work RAM notes (found from RAM logs of a scripted game and the game's 68000 code):
//   0x100452 (u16)       : the time left, from 99
//   0x100480 (u16)       : the player's health, 10 whole
//   0x1004D6 (u32)       : the player's own block: +4 its stage, +6 its part, +10 lives; the long at 0x1004DA its score: the
//                          last four digits, then those above them
//   0x100590 (u16)       : 1 as a stage is played; 0x1005C2 (u16): 0 then, 5 the demonstrations and How to play, 6 a game's
//                          stage being set up
//   0x1005AC, 0x1005AE   : where the player is on the screen
//   0x10667A (u16)       : the stage, 1 to 5 (6 the screen after the last life); 0x106680: the part of it. Each has a place in the table
//                          at 02A29C, 16 bytes a part, 256 a stage; the 16th part's is the boss's
//   0x106F54 (u16)       : 0 until the boss's place is reached, 1 as the boss comes, 2 as it fights, 3 once beaten (its bonus counts the
//                          time left down); 0x1067BE (u16) not 0: a life is lost
//   0x106688, 0x1066C0   : the scenery before and behind: +0 (u32) its map, the numbers of blocks 4 tiles by 4, +4, +6 (u16) its
//                          width and height in them, +0E (u32) the blocks, no width: there is none. Sprites 33-64 and 1-32, a column for each 16 pixels
//                          of the map, going round. 0x10061C, 0x10061E and 0x1067BA, 0x1067BC: how far each is moved
//   0x109CE0             : the player: +0E (u16) the frame of its animation, +1A not 0: facing left, +30 (u16) frames for which nothing
//                          harms it, +3E 2 as the sword is swung, +54 (u32) its frames' boxes
//   0x109E9A             : the sword: +14, +16 where it is, +18 its box, about that
//   objects, 0x9A each   : +0 (u32) their frames' boxes, +0C (u32) the lists of those of several, +18 (u16) not 0: what it is, +1A (s8)
//                          not 0: it is active, +1C, +1E where it is on the screen, +2C (u16) the frame, +30 (u8) struck, +34 (u8) not
//                          0: facing the other way, +3C (u8), +54, +5A (u16) not 0: it neither harms nor is hit, +50 (u16) the harm it
//                          does, +52 (u16) not 0: it can be hit, +38 (u16) the strength it has left
//     0x10701A enemies (one more than the word at 0x106F4E), 0x109600 7 of the enemies' shots, 0x107C22 6 of the
//     player's, 0x106F80 its charm, 0x108790 its sword's stroke, 0x1083F4 4 things to break, 0x109432 3 things to take
// A frame's boxes are 16 bytes each: the place it is about, then left, top, right and bottom.
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    constexpr uint32_t kTime = 0x100452, kHealth = 0x100480, kBlock = 0x1004D6, kScoreAt = 0x1004DA, kPlaying = 0x100590, kStep = 0x1005C2;
    constexpr uint32_t kPlace = 0x1005AC, kStage = 0x10667A, kPart = 0x106680, kEnemyLast = 0x106F4E, kBoss = 0x106F54, kOver = 0x1067BE;
    constexpr uint32_t kPlayer = 0x109CE0, kSafe = kPlayer + 0x30, kSword = 0x109E9A, kSwing = 0x108790;
    constexpr uint32_t kObjectSize = 0x9A, kEnemies = 0x10701A, kEnemyShots = 0x109600, kShots = 0x107C22, kCharm = 0x106F80;
    constexpr uint32_t kThings = 0x1083F4, kItems = 0x109432;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 5, kBossPart = 15, kFull = 10, kTimeFull = 99, kBeaten = 3;
    constexpr int kBossFrom[kStages] = {3, 5, 4, 4, 1}; // the part each stage's boss is in (the table's 16th)

    constexpr uint32_t kNewGamePc = 0x009542; // a new game's stage and part have been read from its player's block
    constexpr uint32_t kSetUpPc = 0x02A8D8;   // a stage set up from its beginning, and
    constexpr uint32_t kSetUpPartPc = 0x02A21E; // from the part at 0x106680

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const int stage = Word(b, kStage);
        return InGame(b) && Word(b, kPlaying) == 1 && Word(b, kStep) == 0 && Word(b, kBoss) != kBeaten && Word(b, kOver) == 0 && stage >= 1 && stage <= kStages ? stage - 1 : -1;
    }
    bool InStage(const Board &b) {
        return CurrentStage(b) >= 0;
    }
    uint32_t Block(const Board &b) {
        const uint32_t block = Long(b, kBlock);
        return block >= 0x100000 && block < 0x10F000 ? block : 0;
    }

    // Start at stage: a new game's first stage is the chosen one
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (!InGame(b)) {
            return false;
        }
        if (stage >= 0 && stage < kStages) {
            SetWord(b, kStage, static_cast<uint16_t>(stage + 1));
            SetWord(b, kPart, 0);
        }
        return false;
    }
    // Start in the stage at the boss: a stage set up from its beginning is set up from the boss's part instead
    bool SetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (runngun::ChosenPoint(b) < 0 || !InGame(b) || (Word(b, kStep) != 0 && Word(b, kStep) != 6) || Word(b, kStage) < 1 || Word(b, kStage) > kStages) {
            return false;
        }
        SetWord(b, kPart, kBossPart);
        c.pc = kSetUpPartPc;
        return true;
    }

    void Invincible(Board &b, bool on) {
        if (on && InStage(b) && Word(b, kHealth) > 0 && Word(b, kSafe) < 3) {
            SetWord(b, kSafe, 3);
        }
    }
    void InfiniteHealth(Board &b) {
        if (InStage(b) && Word(b, kHealth) > 0 && Word(b, kHealth) < kFull) {
            SetWord(b, kHealth, kFull);
        }
    }
    void InfiniteLives(Board &b) {
        const uint32_t block = Block(b);
        if (block && InStage(b) && Word(b, block + 10) < 3) {
            SetWord(b, block + 10, 3);
        }
    }
    void InfiniteTime(Board &b) {
        if (InStage(b) && Word(b, kTime) > 0 && Word(b, kTime) < kTimeFull) {
            SetWord(b, kTime, kTimeFull);
        }
    }

    int RomWord(const Board &b, uint32_t at) {
        if (at >= 0x200000) {
            at = b.l.bankBase + (at & 0xFFFFF);
        }
        return at + 1 < b.program.size() ? static_cast<int16_t>(b.program[at] << 8 | b.program[at + 1]) : 0;
    }

    HitBox Placed(int x, int y, int left, int top, int right, int bottom, bool flipped, HitBox::Kind kind, int owner) {
        if (flipped) {
            const int was = left;
            left = -right, right = -was;
        }
        HitBox made{static_cast<float>(x + left), static_cast<float>(y + top), static_cast<float>(x + right + 1), static_cast<float>(y + bottom + 1), kind, 2};
        made.owner = static_cast<uint8_t>(owner);
        return made;
    }
    // The box at `box`, as the game places it (02D2FE)
    void Add(const Board &b, std::vector<HitBox> &out, uint32_t box, int x, int y, bool flipped, HitBox::Kind kind, int owner) {
        const int ax = RomWord(b, box), ay = RomWord(b, box + 2);
        const int left = RomWord(b, box + 4), top = RomWord(b, box + 6), right = RomWord(b, box + 8), bottom = RomWord(b, box + 10);
        if (left != right || top != bottom) {
            out.push_back(Placed(x, y, left - ax, top - ay, right - ax, bottom - ay, flipped, kind, owner));
        }
    }
    void AddObject(const Board &b, std::vector<HitBox> &out, uint32_t at, uint32_t frame, HitBox::Kind kind, int owner) {
        Add(b, out, Long(b, at) + frame * 16, SWord(b, at + 0x1C), SWord(b, at + 0x1E), Byte(b, at + 0x34) != 0, kind, owner);
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const int x = SWord(b, kPlace), y = SWord(b, kPlace + 2);
        if (Word(b, kHealth) != 0 && (Word(b, kSafe) == 0 || runngun::Protected(b))) {
            Add(b, out, Long(b, kPlayer + 0x54) + Word(b, kPlayer + 0x0E) * 16u, x, y, Word(b, kPlayer + 0x1A) != 0, HitBox::Ship, 0);
        }
        if (Word(b, kPlayer + 0x3E) == 2 && Word(b, kSwing + 0x18) != 0 && (Long(b, kSword + 0x18) != 0 || Long(b, kSword + 0x1C) != 0)) {
            out.push_back(Placed(SWord(b, kSword + 0x14), SWord(b, kSword + 0x16), SWord(b, kSword + 0x18), SWord(b, kSword + 0x1A),
                                 SWord(b, kSword + 0x1C), SWord(b, kSword + 0x1E), false, HitBox::Shot, 0));
        }
        for (uint32_t n = 0; n < 6; n++) {
            const uint32_t shot = kShots + n * kObjectSize;
            if (Word(b, shot + 0x18) != 0 && Word(b, shot + 0x50) != 0) {
                AddObject(b, out, shot, Word(b, shot + 0x2C), HitBox::Shot, 0);
            }
        }
        if (Word(b, kCharm + 0x18) != 0) {
            AddObject(b, out, kCharm, Word(b, kCharm + 0x2C), HitBox::Shot, 0);
        }
        const uint32_t enemies = Word(b, kEnemyLast) + 1u;
        for (uint32_t n = 0; n < enemies && n < 20; n++) {
            const uint32_t enemy = kEnemies + n * kObjectSize;
            if (Word(b, enemy + 0x18) == 0 || static_cast<int8_t>(Byte(b, enemy + 0x1A)) < 1 || Byte(b, enemy + 0x30) != 0 || Byte(b, enemy + 0x3C) != 0 ||
                Word(b, enemy + 0x54) != 0 || Word(b, enemy + 0x5A) != 0) {
                continue;
            }
            const bool hit = Word(b, enemy + 0x38) != 0 && Word(b, enemy + 0x52) != 0, harms = Word(b, enemy + 0x50) != 0;
            if (!hit && !harms) {
                continue;
            }
            const HitBox::Kind kind = hit ? HitBox::Body : HitBox::Bullet;
            const uint32_t frame = Word(b, enemy + 0x2C);
            if (Word(b, enemy + 0x18) == 0x4D || Word(b, enemy + 0x18) == 0x4E) {
                // (the largest have several to a frame)
                const uint32_t list = Long(b, enemy + 0x0C) + frame * 4;
                const int first = RomWord(b, list), count = RomWord(b, list + 2);
                for (int i = 0; i < count && i < 16; i++) {
                    AddObject(b, out, enemy, static_cast<uint32_t>(first + i), kind, 2);
                }
            } else {
                AddObject(b, out, enemy, frame, kind, 2);
            }
        }
        for (uint32_t n = 0; n < 7; n++) {
            const uint32_t shot = kEnemyShots + n * kObjectSize;
            if (Word(b, shot + 0x18) != 0 && Byte(b, shot + 0x1A) != 0 && Byte(b, shot + 0x30) == 0 && Word(b, shot + 0x54) == 0 && Word(b, shot + 0x50) != 0) {
                AddObject(b, out, shot, Word(b, shot + 0x2C), HitBox::Bullet, 2);
            }
        }
        for (uint32_t n = 0; n < 4; n++) {
            const uint32_t thing = kThings + n * kObjectSize;
            if (Word(b, thing + 0x18) != 0 && Byte(b, thing + 0x30) == 0) {
                AddObject(b, out, thing, 0, HitBox::Body, 2);
            }
        }
        for (uint32_t n = 0; n < 3; n++) {
            const uint32_t item = kItems + n * kObjectSize;
            if (Word(b, item + 0x18) != 0 && Byte(b, item + 0x30) == 0) {
                AddObject(b, out, item, 0, HitBox::Pickup, 2);
            }
        }
    }

    // Widescreen: the game writes a column of the scenery as it comes to the board's picture, so those past its edges are
    // read from the maps here
    struct Plane {
        uint32_t block, x, y;
        int first;
        uint16_t palettes;
    };
    constexpr Plane kPlanes[2] = {{0x106688, 0x10061C, 0x10061E, 33, 0x1000}, {0x1066C0, 0x1067BA, 0x1067BC, 1, 0x2000}};
    constexpr int kBlockPixels = 64;
    int PlaneWidth(const Board &b, const Plane &p) {
        return Word(b, p.block + 4) * kBlockPixels;
    }
    // Where the plane's left edge is seen from the board's (the sprites' place: the work RAM may be a frame ahead)
    int Moved(const Board &b, const Plane &p) {
        const int at = SWord(b, p.x), shown = b.video.s.vram[0x8400 + p.first] >> 7;
        return at + (((shown - at + 256) & 511) - 256);
    }
    void PlaceColumns(Board &b) {
        auto &video = b.video;
        video.placed.clear();
        // (the view stays inside the map of the scenery before)
        const int least = Moved(b, kPlanes[0]), most = least + PlaneWidth(b, kPlanes[0]) - NeoVideo::kWideWidth;
        video.viewLeft = std::max(least, std::min(most, -NeoVideo::kMargin));
        for (const Plane &p : kPlanes) {
            const int moved = Moved(b, p), wide = Word(b, p.block + 4), high = Word(b, p.block + 6), top = SWord(b, p.y) >> 4;
            const uint32_t map = Long(b, p.block), blocks = Long(b, p.block + 0x0E);
            if (wide == 0) {
                continue;
            }
            const int from = (video.viewLeft - moved) >> 4;
            for (int column = from; column < from + 32; column++) {
                NeoVideo::PlacedColumn made{};
                made.sprite = p.first + (column & 31);
                made.x = moved + column * 16;
                made.given = made.x <= -16 || made.x >= 320;
                if (made.given) {
                    // (the scenery behind may be a picture as wide as the board's: past its ends it is seen as in a mirror)
                    const bool mirrored = column < 0 || column >= wide * 4;
                    const int at = std::clamp(column < 0 ? -1 - column : mirrored ? wide * 8 - 1 - column : column, 0, wide * 4 - 1);
                    std::copy_n(&video.s.vram[(p.first + (at & 31)) * 64], 64, made.words);
                    for (int row = std::max(top, 0); row < top + 32 && row < high * 4; row++) {
                        const uint32_t block = static_cast<uint16_t>(RomWord(b, map + static_cast<uint32_t>((row >> 2) * wide + (at >> 2)) * 2));
                        const uint32_t tile = blocks + block * 64 + static_cast<uint32_t>((row & 3) * 16 + (at & 3) * 4);
                        made.words[(row & 31) * 2] = static_cast<uint16_t>(RomWord(b, tile));
                        made.words[(row & 31) * 2 + 1] = static_cast<uint16_t>(RomWord(b, tile + 2) + p.palettes);
                    }
                    for (int row = 0; mirrored && row < 32; row++) {
                        made.words[row * 2 + 1] ^= 1;
                    }
                }
                video.placed.push_back(made);
            }
        }
    }
    bool Scenery(Board &b) {
        // (the bosses' places, and what is said before them, are no wider than the board's picture; the last stage's have
        // nothing drawn past it)
        if (Word(b, kPart) == kBossPart || Word(b, kBoss) != 0 || PlaneWidth(b, kPlanes[0]) < 512) {
            return false;
        }
        b.video.fixEdges = true; // (the black line along the top)
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through the character and How to play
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
                AddHook(kSetUpPc, "a stage set up", SetUp);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.points = {"Boss"};
        f.atPoint = [](const Board &b, int) { return Word(b, kBoss) != 0 || Word(b, kPart) >= kBossFrom[Word(b, kStage) - 1]; };
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) {
            const uint32_t at = Long(b, kScoreAt);
            return InGame(b) && at >= 0x100000 && at < 0x10F000 ? Word(b, at + 2) * 10000u + Word(b, at) : 0u;
        };
        f.scenery = Scenery;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Bullet) | (1u << HitBox::Shot) | (1u << HitBox::Pickup);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6B28, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
