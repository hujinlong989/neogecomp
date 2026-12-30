// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Commando (1992, Alpha Denshi): facts for the run-and-gun toolkit (runtime/runngun.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x10B0C6, 0x10B0C7   : which stage of the game's seven, 0-6, and which of the six orders of the ages this game has
//   0x10B0C4, 0x10B0DE   : a full clock, seconds, and full energy (u16)
//   0x10B0C9 (u8)        : nothing hurts the players
//   0x10B40E (u8)        : bit n = player n is in play
//   0x106000 + n * 0x100 : player n: +02 lives, BCD; +06 (u32) score, BCD; +28 (u16) the clock, seconds; +30 (u16) energy
//   0x100000 + n * 0x100 : player n's object. An object: +00, +02 (u16) how far up and across it is, 128 a pixel; +08 (u16) its
//                          shape, in the table at 0A8000 (a box: how far down its top is, its height, its left side, its width; then
//                          the boxes within it, to a 0); +21 bit 7 = turned; +24, +22 (u16) its middle; +26 (u16) its size, FFFF full
//   0x101500-0x1034FF    : the players' shots, 0x80 each; +28 = in use
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "ngcd.h"
#include "songs.h"
#include <algorithm>

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::Word;

    constexpr uint32_t kStage = 0x10B0C6, kTimeFull = 0x10B0C4, kEnergyFull = 0x10B0DE, kSafe = 0x10B0C9, kPlaying = 0x10B40E;
    constexpr uint32_t kPlayers = 0x106000, kObjects = 0x100000, kPlayerSize = 0x100, kShots = 0x101500, kShotsEnd = 0x103500, kObjectSize = 0x80;
    constexpr uint32_t kShapes = 0x0A8000;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 7, kOne = 128, kLeft = 128, kDown = 360; // (the screen's corner)
    constexpr uint8_t kSafeByUs = 0x53;

    constexpr uint32_t kStagePc = 0x015EC8;  // the stage about to be looked up in the game's order
    constexpr uint32_t kTouchPc = 0x01EC16;  // an object (A5) about to be tried against the players, D1 = what it takes
    constexpr uint32_t kTargetPc = 0x01ECE2; // an object (A5) about to be tried against the players' shots

    // What was tried against the players and their shots, for the picture of the boxes only
    struct Tried {
        uint64_t frame;
        uint32_t object;
        bool hurts, target;
    };
    std::vector<Tried> tried;

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    uint32_t Player(const Board &b, uint32_t side) {
        return InGame(b) && (Byte(b, kPlaying) >> side & 1) != 0 && Word(b, kEnergyFull) != 0 ? kPlayers + side * kPlayerSize : 0;
    }
    bool InStage(const Board &b) {
        return Byte(b, kStage) < kStages && (Player(b, 0) != 0 || Player(b, 1) != 0);
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Byte(b, kStage) : -1;
    }

    // A new game's first stage is the chosen one of its order
    bool StageKnown(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int chosen = runngun::TargetStage(b);
        if (InGame(b) && Byte(b, kStage) == 0 && chosen > 0 && chosen < kStages) {
            SetByte(b, kStage, static_cast<uint8_t>(chosen));
        }
        return false;
    }
    void Note(M68K &c, bool target) {
        const Board &b = static_cast<Board &>(c.bus);
        if (tried.empty() || tried.back().frame != b.frame) {
            tried.clear();
        }
        const uint32_t object = c.a[5] & 0xFFFFFF;
        for (Tried &one : tried) {
            if (one.object == object) {
                one.hurts = one.hurts || (!target && (c.d[1] & 0xFFFF) != 0);
                one.target = one.target || target;
                return;
            }
        }
        tried.push_back({b.frame, object, !target && (c.d[1] & 0xFFFF) != 0, target});
    }
    bool Touch(M68K &c) {
        Note(c, false);
        return false;
    }
    bool Target(M68K &c) {
        Note(c, true);
        return false;
    }

    void Invincible(Board &b, bool on) {
        if (on && InStage(b)) {
            SetByte(b, kSafe, kSafeByUs);
        } else if (b.l.cartVectors && b.frame >= kBooted && !on && Byte(b, kSafe) == kSafeByUs) {
            SetByte(b, kSafe, 0);
        }
    }
    void InfiniteHealth(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Word(b, player + 0x30) < 0x8000) {
                SetWord(b, player + 0x30, Word(b, kEnergyFull));
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Byte(b, player + 0x02) < 2) {
                SetByte(b, player + 0x02, 2);
            }
        }
    }
    void InfiniteTime(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Word(b, player + 0x28) != 0) {
                SetWord(b, player + 0x28, Word(b, kTimeFull));
            }
        }
    }

    uint16_t Program(const Board &b, uint32_t address) {
        return static_cast<uint16_t>(b.program[address] << 8 | b.program[address + 1]);
    }
    void AddBox(const Board &b, uint32_t object, uint32_t box, HitBox::Kind kind, uint8_t owner, std::vector<HitBox> &out) {
        const auto part = [&](int n) { return static_cast<int>(static_cast<int16_t>(Program(b, box + 2 * n))); };
        const int size = (Word(b, object + 0x26) & 0xFF) + 1, sizeAcross = (Word(b, object + 0x26) >> 8) + 1;
        const int middle = Word(b, object + 0x24), middleAcross = Word(b, object + 0x22);
        // From the object's place to the box's sides, drawn in towards its middle as the object is
        const auto up = [&](int from) { return -middle + (middle - from) * size / 256; };
        const auto across = [&](int from) { return middleAcross + (from - middleAcross) * sizeAcross / 256; };
        const int top = Word(b, object) + up(part(0)), bottom = Word(b, object) + up(part(0) + part(1));
        int left = across(part(2)), right = across(part(2) + part(3));
        if ((Byte(b, object + 0x21) & 0x80) != 0) {
            std::swap(left, right);
            left = 2 * middleAcross - left;
            right = 2 * middleAcross - right;
        }
        const float x = static_cast<float>(Word(b, object + 0x02) + left) / kOne - kLeft, x1 = static_cast<float>(Word(b, object + 0x02) + right) / kOne - kLeft;
        const float y = kDown - static_cast<float>(top) / kOne, y1 = kDown - static_cast<float>(bottom) / kOne;
        if (x1 - x < 1 || y1 - y < 1 || x1 < 0 || x > 320 || y1 < 0 || y > 224) {
            return;
        }
        const float grow = kind == HitBox::Shot && x1 - x < 3 ? 1.5f : 0.0f; // (a shot's box is a single pixel: made large enough to see)
        HitBox made{x - grow, y - grow, x1 + grow, y1 + grow, kind, 2};
        made.owner = owner;
        out.push_back(made);
    }
    void AddObject(const Board &b, uint32_t object, HitBox::Kind kind, uint8_t owner, std::vector<HitBox> &out) {
        const uint32_t at = kShapes + (Word(b, object + 0x08) & 0x7FFE);
        const uint32_t shape = static_cast<uint32_t>(Program(b, at)) << 16 | Program(b, at + 2);
        if (shape < kShapes || shape >= 0xFFF00 || (Program(b, shape) | Program(b, shape + 2)) == 0) {
            return;
        }
        if (Program(b, shape + 8) == 0) {
            AddBox(b, object, shape, kind, owner, out);
        }
        for (uint32_t n = 0; n < 16 && Program(b, shape + 8 + 8 * n) != 0; n++) {
            AddBox(b, object, shape + 8 + 8 * n, kind, owner, out);
        }
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        for (const Tried &one : tried) {
            if (one.frame <= b.frame && one.frame + 1 >= b.frame) {
                AddObject(b, one.object, one.target ? HitBox::Body : one.hurts ? HitBox::Bullet : HitBox::Pickup, 2, out);
            }
        }
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t object = kObjects + side * kPlayerSize;
            if (Player(b, side) && (Byte(b, object + 0xC0) == 0 || runngun::Protected(b))) {
                AddObject(b, object, HitBox::Ship, static_cast<uint8_t>(side), out);
            }
        }
        for (uint32_t object = kShots; object < kShotsEnd; object += kObjectSize) {
            if (Byte(b, object + 0x28) != 0) {
                AddObject(b, object, HitBox::Shot, 0, out);
            }
        }
    }

    // A coin, and Start; then the fighter under the marker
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
                AddHook(kStagePc, "stage known", StageKnown);
                AddHook(kTouchPc, "tried against the players", Touch);
                AddHook(kTargetPc, "tried against the shots", Target);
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
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, kPlayers + 0x06)) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Bullet) | (1u << HitBox::Shot) | (1u << HitBox::Pickup);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x04, 0x23, 0xFF, 0}; // (23 to 3F: effects)
        g.soundtrack.noopCmd = 0xFE;
        g.soundtrack.fadeOutCmd = 0xF8;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
