// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Top Hunter: Roddy & Cathy (1994, SNK): facts for the run-and-gun toolkit (runtime/runngun.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x10000C, 0x100014 (u32) : the players' scores, BCD
//   0x100093 (u8)        : bit 0 = the demo
//   0x100095 (u8)        : bit 0 = a stage is played, bit 6 = its boss has come
//   0x10009E (u8)        : bits 0-3 = the worlds cleared
//   0x1000A0 + n * 0x100 : 128 objects: +00 (u32) routine, 0 = none; +10 (8 letters) its name; +18, +1C (s16) X and Y in
//                          the stage; +2C (u16) depth, 5000 and up on the front layer; +31 bit 0 = facing right;
//                          +58..5B (s8) its body, right, left, down and up from there; +5C..5F its blow, on while +65;
//                          +61 (u8) health; +63 (u8) frames it cannot be hurt for; +91 a player's fist, flying
//   0x108CBA, 0x108CBC (u16) : the world (4 = the last fight) and the round in it, 0..2
//   0x108CC2 (u8)        : seconds left, BCD
//   0x108CDC, 0x108CE0 (u32) : the players' objects; 0x108CEC, 0x108CF0: their fists
//   0x108D1C, 0x108D20 (u16) : lives, this one too
//   0x109BEC, 0x109BF0, 0x109BF4, 0x109BF8 (u16) : the front layer's X and Y, the back layer's
#include "../../../runtime/native68k.h"
#include "../../../runtime/ring.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

#include <cstring>

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::FromBcd;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    constexpr uint32_t kScore = 0x10000C, kDemo = 0x100093, kPlay = 0x100095, kCleared = 0x10009E;
    constexpr uint32_t kObjects = 0x1000A0, kObjectSize = 0x100, kObjectCount = 0x80;
    constexpr uint32_t kWorld = 0x108CBA, kRound = 0x108CBC, kSeconds = 0x108CC2, kLives = 0x108D1C;
    constexpr uint32_t kPlayers = 0x108CDC, kFists = 0x108CEC;
    constexpr uint32_t kFrontX = 0x109BEC, kFrontY = 0x109BF0, kBackX = 0x109BF4, kBackY = 0x109BF8;
    constexpr uint32_t kStartX = 0x108C4E, kStartY = 0x108C50, kStartBackX = 0x108C52, kStartBackY = 0x108C54;
    constexpr uint32_t kFrontList = 0x10C156, kBackList = 0x10C15A; // (the next object of each layer's list)
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint8_t kHealthFull = 0x40;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 13;

    constexpr uint32_t kBeginPc = 0x00AF7C;    // a stage about to be set up: its world and round
    constexpr uint32_t kScrolledPc = 0x002E8A; // ... where in it the players begin, just set
    constexpr uint32_t kListedPc = 0x00B04C;   // ... the first of its objects still ahead, just found
    // In each stage's list, the object that locks the screen and brings the boss: its routine (+00), and before it where (-8, -6)
    constexpr uint32_t kBossObjects[kStages] = {0x089562, 0x089F5A, 0x08AAFA, 0x08B408, 0x08BCE0, 0x08C8DE, 0x08D2E0,
                                                0x08DB3C, 0x08E5E4, 0x08ECC4, 0x08F38C, 0x08FD1C, 0x0908BE};

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && (Byte(b, kDemo) & 1) == 0 &&
               (Byte(b, kBiosPlayers) != 0 || Byte(b, kBiosPlayers + 1) != 0);
    }
    bool InStage(const Board &b) {
        return InGame(b) && (Byte(b, kPlay) & 1) != 0 && Word(b, kWorld) <= 4 && Word(b, kRound) < 3;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Word(b, kWorld) * 3 + (Word(b, kWorld) < 4 ? Word(b, kRound) : 0) : -1;
    }
    bool AtBoss(const Board &b, int) {
        return InStage(b) && (Byte(b, kPlay) & 0x40) != 0;
    }

    // The first stage of a game: the one chosen, whatever world was picked
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage >= 0 && stage < kStages && InGame(b) && (Byte(b, kCleared) & 0x0F) == 0 && Word(b, kRound) == 0 &&
            Word(b, kWorld) < 4) {
            SetWord(b, kWorld, static_cast<uint16_t>(stage / 3));
            SetWord(b, kRound, static_cast<uint16_t>(stage % 3));
        }
        return false;
    }
    // Start in the stage at its boss: the screen begins at the place that brings it, and the objects from a screen before
    uint32_t BossObject(const Board &b) {
        const int stage = Word(b, kWorld) * 3 + (Word(b, kWorld) < 4 ? Word(b, kRound) : 0);
        return runngun::ChosenPoint(b) == 0 && !runngun::InScoreAttack(b) && InGame(b) && stage < kStages ? kBossObjects[stage] : 0;
    }
    int FrontX(int back) { // (it goes by a quarter faster)
        return back * 5 / 4;
    }
    bool Listed(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t object = BossObject(b);
        for (const uint32_t list : {kFrontList, kBackList}) {
            const int from = object ? (list == kFrontList ? FrontX(b.Read16(object - 8)) : b.Read16(object - 8)) - 0x140 : 0;
            uint32_t at = Long(b, list);
            for (int n = 0; object && n < 64 && b.Read16(at - 6) >= from && b.Read16(at - 6) < 0x7FFF; n++) {
                at -= 8;
            }
            SetWord(b, list, static_cast<uint16_t>(at >> 16));
            SetWord(b, list + 2, static_cast<uint16_t>(at));
        }
        return false;
    }
    bool Scrolled(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t object = BossObject(b);
        if (!object) {
            return false;
        }
        const int x = b.Read16(object - 8), y = b.Read16(object - 6);
        for (const uint32_t at : {kFrontX, kStartX}) {
            SetWord(b, at, static_cast<uint16_t>(FrontX(x)));
        }
        for (const uint32_t at : {kBackX, kStartBackX}) {
            SetWord(b, at, static_cast<uint16_t>(x));
        }
        for (const uint32_t at : {kFrontY, kBackY, kStartY, kStartBackY}) {
            SetWord(b, at, static_cast<uint16_t>(y));
        }
        return false;
    }

    uint32_t Player(const Board &b, uint32_t side) {
        const uint32_t object = Long(b, kPlayers + side * 4);
        return Byte(b, kBiosPlayers + side) == 1 && object >= kObjects && object < kObjects + kObjectSize * kObjectCount ? object : 0;
    }
    void Invincible(Board &b, bool on) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (on && InStage(b) && player && Byte(b, player + 0x61) != 0) {
                SetByte(b, player + 0x62, 0);
                SetByte(b, player + 0x63, 3);
            }
        }
    }
    void InfiniteHealth(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (InStage(b) && player && Byte(b, player + 0x61) != 0 && Byte(b, player + 0x61) < kHealthFull) {
                SetByte(b, player + 0x61, kHealthFull);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (InStage(b) && Player(b, side) && Word(b, kLives + side * 4) < 3) {
                SetWord(b, kLives + side * 4, 3);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (InStage(b) && Byte(b, kSeconds) != 0) {
            SetByte(b, kSeconds, 0x99);
        }
    }

    // A box round an object, the four sides from its middle at `sides`
    void Add(const Board &b, std::vector<HitBox> &out, uint32_t object, uint32_t sides, HitBox::Kind kind) {
        const bool front = Word(b, object + 0x2C) >= 0x5000;
        const int x = static_cast<int16_t>(Word(b, object + 0x18) - Word(b, front ? kFrontX : kBackX));
        const int y = static_cast<int16_t>(Word(b, object + 0x1C) - Word(b, front ? kFrontY : kBackY));
        const auto side = [&](uint32_t n) { return static_cast<int>(static_cast<int8_t>(Byte(b, object + sides + n))); };
        const bool flipped = (Byte(b, object + 0x31) & 1) != 0;
        const int right = x + side(flipped ? 1 : 0), left = x - side(flipped ? 0 : 1), down = y + side(2), up = y - side(3);
        if (left < right && up < down && right > 0 && left < 320 && down > 0 && up < 224) {
            out.push_back({static_cast<float>(left), static_cast<float>(up), static_cast<float>(right), static_cast<float>(down), kind, 2});
        }
    }
    bool Named(const char *name, std::initializer_list<const char *> parts) {
        for (const char *part : parts) {
            if (std::strstr(name, part)) {
                return true;
            }
        }
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        uint32_t own[4] = {}; // (the players' objects and fists)
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side), fist = Long(b, kFists + side * 4);
            own[side] = Long(b, kPlayers + side * 4);
            own[2 + side] = fist;
            if (!player) {
                continue;
            }
            if (Byte(b, player + 0x63) == 0 || runngun::Protected(b)) {
                Add(b, out, player, 0x58, HitBox::Ship);
            }
            if (Byte(b, player + 0x65) != 0) {
                Add(b, out, player, 0x5C, HitBox::Shot);
            }
            if (Byte(b, fist + 0x91) != 0) {
                Add(b, out, fist, 0x58, HitBox::Shot);
            }
        }
        for (uint32_t n = 0; n < kObjectCount; n++) {
            const uint32_t object = kObjects + n * kObjectSize;
            if (Long(b, object) == 0 || Long(b, object + 0x58) == 0 || object == own[0] || object == own[1] ||
                object == own[2] || object == own[3]) {
                continue;
            }
            char name[9] = {};
            for (uint32_t i = 0; i < 8; i++) {
                name[i] = static_cast<char>(Byte(b, object + 0x10 + i));
            }
            const uint8_t health = Byte(b, object + 0x61);
            if (Named(name, {"HAND", " ARM ", "SHADOW", "DAMAGE", "DES", "PLAYER"})) {
                continue;
            }
            if (Named(name, {"ITEM", "COIN", "FOOD", "JEWEL", "DOLLER", "TIME ", "TIME-"})) {
                Add(b, out, object, 0x58, HitBox::Pickup);
            } else if (std::strcmp(name, "BULLET  ") == 0) {
                Add(b, out, object, 0x58, HitBox::Shot);
            } else if (Named(name, {"FIRE", "Fire", "TAMA", "BOMB", "bomb", "LASER", "MINE", "WAVE", "SHOT", "BLIZZARD", "DAN "})) {
                Add(b, out, object, 0x58, HitBox::Bullet);
            } else if (health > 0 && health < 0xF0) {
                Add(b, out, object, 0x58, HitBox::Body);
            }
        }
    }

    // Widescreen: the planes' columns past the board's edges, from the maps as 006504-00669C read them: a map's address, how
    // many columns, how many rows, the bits its two flags set and its first tile; a column is a word a row
    struct Plane {
        uint32_t map, x, y;
        int first;
    };
    constexpr Plane kPlanes[2] = {{0x109670, 0x109BEC, 0x109BF0, 177}, {0x109674, 0x109BF4, 0x109BF8, 3}};
    constexpr uint32_t kPalettes = 0xC8000;
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        for (const Plane &plane : kPlanes) {
            const uint32_t map = ring::At(Long(b, plane.map));
            const int across = ring::RomWord(b, map + 4), down = ring::RomWord(b, map + 6), y = Word(b, plane.y) >> 4;
            const uint32_t cells = ring::At(ring::RomLong(b, map)), flags = ring::RomWord(b, map + 8), base = ring::RomWord(b, map + 10);
            ring::Add(b, plane.first, ring::Moved(b, plane.first, Word(b, plane.x)), 0, [&](int column, uint16_t *words) {
                if (column < 0 || column >= across) {
                    return false;
                }
                for (int row = y; row < std::min(y + 16, down); row++) {
                    const uint16_t cell = ring::RomWord(b, cells + static_cast<uint32_t>(column * down + row) * 2);
                    const uint32_t tile = ((cell & 0x3FFF) + base) & 0xFFFF;
                    words[(row & 31) * 2] = static_cast<uint16_t>(tile);
                    words[(row & 31) * 2 + 1] = static_cast<uint16_t>(b.program[kPalettes + tile] << 8 | (cell & 0x8000 ? 1 << (flags >> 8 & 7) : 0) |
                                                                      (cell & 0x4000 ? 1 << (flags & 7) : 0));
                }
                return true;
            });
        }
        ring::Sort(b);
    }
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through how to play and the choice of a world; score attack is player 1's from Start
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
        f.stages = {"Forest 1", "Forest 2", "Forest 3", "Wind 1", "Wind 2", "Wind 3", "Fire 1", "Fire 2", "Fire 3",
                    "Ice 1", "Ice 2", "Ice 3", "Captain Klapton"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "begin", Begin);
                AddHook(kScrolledPc, "scrolled", Scrolled);
                AddHook(kListedPc, "listed", Listed);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.points = {"Boss"};
        f.atPoint = AtBoss;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore)) : 0; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Pickup);
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x724E, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
