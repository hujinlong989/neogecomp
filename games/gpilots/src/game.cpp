// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ghost Pilots (1991, SNK): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x103F00, 0x103F80   : player 1's and player 2's game: +00 (u8) which player; +37 (u8) seaplanes left, 0 = not playing; +3A (u8)
//     the kind of shot; +3C (u16) its power, up to 0x1C, 4 a level; +40 (u8) bombs, up to 9
//   0x102500, 0x103200   : their seaplanes. In them and in every object: +02 (u16) what it is, 4 apart, 0xFFFF = free; +04, +06
//     (s16) its place on the screen, 0x78 and up across, the height counted up; +1C (long) its boxes: how many less one,
//     then from, across, from, up; +26 (u8) frames it can't be hit; +27 (u8) hit
//   0x100000             : 0x80 bytes an object: 74 of the enemies' and the items, then the players' seaplanes, shots and bombs
//   0x10A62E (u16)       : what the program is doing: 0x10 and up is a game being played
//   0x10A624 (u16)       : and within a game, where bit 0 of 0x10A682 is set: the screens between the missions
//   0x10A57A (u16)       : the mission, 0x10 apart: 0, then 0x20 to 0x60 and 0x70 to 0xB0, the two ways through the war (the
//     players choose which comes first), and 0xC0
//   0x10A57E, 0x10A580   : the part of the war being flown (0, 4 or 8, 0xC) and which of the two ways is done
//   0x10A57C (u16)       : the part of the mission; 0x10A582 (u16) how far into it
//   0x10A584, 0x10A586, 0x10A588 : how far its list of events, its waves and its ground have been read
//   0x10A596, 0x10A5A2 (long) : the next event (8 bytes: how far into the mission, what comes) and the next wave; 0x10A606
//     (long) the next piece of ground, 6 bytes, after the one in 0x10A60A
//   0x10A67A (u16)       : how hard the game plays now
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using shmup::Byte;
    using shmup::Long;
    using shmup::SetByte;
    using shmup::SetWord;
    using shmup::SWord;
    using shmup::Word;

    constexpr uint32_t kGames[2] = {0x103F00, 0x103F80}, kPlanes[2] = {0x102500, 0x103200};
    constexpr uint32_t kIs = 0x02, kX = 0x04, kY = 0x06, kBoxes = 0x1C, kLeft = 0x37, kPower = 0x3C, kBombs = 0x40;
    constexpr uint32_t kObjects = 0x100000, kObjectSize = 0x80, kEnemies = 74;
    constexpr uint32_t kShots[2][2] = {{0x102680, 0x103200}, {0x103380, 0x103F00}}; // (their bombs' blasts last)
    constexpr uint32_t kMode = 0x10A62E, kFlags = 0x10A682, kMission = 0x10A57A, kWay = 0x10A57E, kWaysDone = 0x10A580;
    constexpr uint32_t kPart = 0x10A57C, kFar = 0x10A582, kEventsFar = 0x10A584, kWavesFar = 0x10A586, kGroundFar = 0x10A588;
    constexpr uint32_t kEvent = 0x10A596, kWave = 0x10A5A2, kGround = 0x10A606, kGroundNow = 0x10A60A;
    constexpr uint32_t kRank = 0x10A67A, kBoardRank = 0x10FD8A;
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint32_t kHitGroups = 0x030384; // the program's table: what each kind of object is hit by (bit 0 planes, 1 shots, 2 bombs)
    constexpr uint32_t kDamage = 0x0304F4;    // and the harm each does
    constexpr uint64_t kBooted = 300;
    constexpr int kMissions = 12;
    constexpr uint16_t kPlaying = 0x14;
    constexpr uint16_t kNumber[kMissions] = {0, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0xA0, 0xB0, 0xC0};

    constexpr uint16_t kBossComes = 0x0020; // the event before the boss's own: the enemies stop
    constexpr int kEvents = 256;            // (no list is as long)
    constexpr uint16_t kStretch = 0x80;     // one wave and one piece of ground
    constexpr uint16_t kSkipFrom = 0xB0;    // (the ground of missions 2 to 6 has changed to their own by here)
    constexpr uint16_t kSkipFromSlow = 0x20, kSlowMissions = 0x70;

    constexpr uint32_t kScrollPc = 0x001AD0;                        // the mission is about to go on
    constexpr uint32_t kBeginPc = 0x02BBAC;                         // a mission is about to be set up
    constexpr uint32_t kHitPc = 0x00F9B0, kHitDonePc = 0x00F9B6;    // what is in a0 has been hit

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && Word(b, kMode) == kPlaying;
    }
    bool InStage(const Board &b) {
        return InGame(b) && (Byte(b, kFlags) & 1) == 0;
    }
    bool Playing(const Board &b, int side) {
        return InStage(b) && Byte(b, kGames[side] + kLeft) != 0;
    }
    int Stage(const Board &b) {
        if (InStage(b)) {
            for (int n = 0; n < kMissions; n++) {
                if (Word(b, kMission) == kNumber[n]) {
                    return n;
                }
            }
        }
        return -1;
    }

    int RomByte(const Board &b, uint32_t address) {
        return address < b.program.size() ? b.program[address] : 0;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(RomByte(b, address) << 8 | RomByte(b, address + 1));
    }
    void SetLong(Board &b, uint32_t address, uint32_t value) {
        SetWord(b, address, static_cast<uint16_t>(value >> 16));
        SetWord(b, address + 2, static_cast<uint16_t>(value));
    }
    // The part of a mission that ends with its boss (the ones after the first take off first)
    bool BossPart(const Board &b) {
        return Word(b, kPart) == (Word(b, kMission) == 0 ? 0 : 4);
    }
    // Its boss has come: the event before was the enemies' stop
    bool BossOn(const Board &b) {
        const uint32_t event = Long(b, kEvent);
        return InStage(b) && event >= 16 && (!BossPart(b) || RomWord(b, event - 14) == kBossComes);
    }
    // Straight to the boss: the mission is moved on by whole stretches, its lists of events, waves and ground with it, to
    // just before the enemies' stop
    bool Scroll(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint16_t far = Word(b, kFar);
        if (!shmup::ToBoss(b) || !InStage(b) || !BossPart(b) || far < (Word(b, kMission) >= kSlowMissions ? kSkipFromSlow : kSkipFrom) || far >= 0x8000) {
            return false;
        }
        uint32_t event = Long(b, kEvent);
        for (int n = 0; RomWord(b, event + 2) != kBossComes; n++, event += 8) {
            if (n == kEvents || RomWord(b, event) == -1) {
                return false;
            }
        }
        const int stretches = (RomWord(b, event) - far - 0x10) / kStretch;
        if (stretches <= 0) {
            return false;
        }
        SetLong(b, kEvent, event);
        uint32_t wave = Long(b, kWave);
        for (int n = 0; n < stretches; n++, wave += 2) {
            while (RomWord(b, wave) != -1) {
                wave += 4;
            }
        }
        SetLong(b, kWave, wave);
        const uint32_t ground = Long(b, kGround) + 6 * static_cast<uint32_t>(stretches);
        SetLong(b, kGround, ground);
        for (uint32_t n = 0; n < 6; n += 2) {
            SetWord(b, kGroundNow + n, static_cast<uint16_t>(RomWord(b, ground - 6 + n) + (Word(b, kGroundNow + n) & 0x1F)));
        }
        for (const uint32_t at : {kFar, kEventsFar, kWavesFar, kGroundFar}) {
            SetWord(b, at, static_cast<uint16_t>(Word(b, at) + stretches * kStretch));
        }
        return false;
    }

    // The words of a game saved on a memory card, as the program sets them when it loads one (029B1C)
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int mission = shmup::TargetStage(b);
        if (mission > 0 && mission < kMissions && Word(b, kMission) == 0 && Word(b, kWay) == 0) {
            const int way = mission <= 5 ? 0 : mission <= 10 ? 1 : 2; // (the second way is flown with the first done)
            SetWord(b, kMission, kNumber[mission]);
            SetWord(b, kWay, static_cast<uint16_t>(4 + 4 * way));
            SetWord(b, kWaysDone, way == 0 ? 0 : way == 1 ? 4 : 0xC);
            SetWord(b, kRank, static_cast<uint16_t>(Byte(b, kBoardRank) + (way > 0 ? 1 : 0)));
        }
        return false;
    }
    bool Hit(M68K &c) {
        const uint32_t object = c.a[0] & 0xFFFFFF;
        if ((object != kPlanes[0] && object != kPlanes[1]) || !shmup::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        c.pc = kHitDonePc;
        return true;
    }

    template <typename F> void EachPlayer(Board &b, F f) {
        for (int side = 0; side < 2; side++) {
            if (Playing(b, side)) {
                f(kGames[side]);
            }
        }
    }
    void InfiniteShips(Board &b) {
        EachPlayer(b, [&](uint32_t game) {
            if (Byte(b, game + kLeft) < 3) {
                SetByte(b, game + kLeft, 3);
            }
        });
    }
    void InfiniteBombs(Board &b) {
        EachPlayer(b, [&](uint32_t game) {
            if (Byte(b, game + kBombs) < 3) {
                SetByte(b, game + kBombs, 3);
            }
        });
    }
    void MaxPower(Board &b) {
        EachPlayer(b, [&](uint32_t game) { SetWord(b, game + kPower, 0x1C); });
    }

    // A player's object is the other way round from an enemy's in the program's test: its box runs back from its place
    void Add(const Board &b, std::vector<HitBox> &out, uint32_t object, HitBox::Kind kind, bool ours) {
        const uint32_t boxes = Long(b, object + kBoxes) & 0xFFFFFF;
        if (Word(b, object + kIs) == 0xFFFF || boxes == 0) {
            return;
        }
        const int count = RomWord(b, boxes) + 1;
        for (int n = 0; n < count && n < 16; n++) {
            const uint32_t box = boxes + 2 + 8 * static_cast<uint32_t>(n);
            const int across = RomWord(b, box + 2), up = RomWord(b, box + 6);
            const int x = SWord(b, object + kX) - 0x78 + (ours ? -RomWord(b, box) - across : RomWord(b, box));
            const int y = SWord(b, object + kY) + (ours ? -RomWord(b, box + 4) - up : RomWord(b, box + 4));
            const int top = 0x160 - y - up, bottom = 0x160 - y;
            if (across <= 0 || up <= 0 || x + across <= 0 || x >= 320 || bottom <= 0 || top >= 224) {
                continue;
            }
            out.push_back({static_cast<float>(x), static_cast<float>(top), static_cast<float>(x + across),
                           static_cast<float>(bottom), kind, 2});
        }
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        for (uint32_t n = 0; n < kEnemies; n++) {
            const uint32_t object = kObjects + n * kObjectSize, is = Word(b, object + kIs);
            if (is == 0xFFFF) {
                continue;
            }
            const int by = RomByte(b, kHitGroups + is / 4);
            if (by != 0) {
                Add(b, out, object,
                    RomByte(b, kDamage + is / 4) == 0 ? HitBox::Pickup
                    : (by & 2) == 0                   ? HitBox::Bullet
                    : (by & 1) == 0                   ? HitBox::Ground
                                                      : HitBox::Body,
                    false);
            }
        }
        for (int side = 0; side < 2; side++) {
            if (!Playing(b, side)) {
                continue;
            }
            for (uint32_t object = kShots[side][0]; object < kShots[side][1]; object += kObjectSize) {
                Add(b, out, object, HitBox::Shot, true);
            }
            Add(b, out, kPlanes[side], HitBox::Ship, true);
        }
    }

    // A coin, Start, then A through How to play and the choice of bombs
    int UnseenTo(Board &b, int stage, bool) {
        if (b.frame >= 5000u || Stage(b) == stage) {
            return -1;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        return t < 4 ? kUnseenCoin : t >= 10 && t < 14 ? kUnseenStart : t >= 20 && t < 24 ? static_cast<int>(kInButton1) : 0;
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Mission 1", "Mission 2", "Mission 3", "Mission 4", "Mission 5", "Mission 6",
                    "Mission 7", "Mission 8", "Mission 9", "Mission 10", "Mission 11", "Mission 12"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "a mission begins", Begin);
                AddHook(kScrollPc, "a mission goes on", Scroll);
                AddHook(kHitPc, "a seaplane is hit", Hit);
            }
        };
        f.stage = Stage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &, bool) {}; // (the hook of the hits does it)
        f.infiniteShips = InfiniteShips;
        f.infiniteBombs = InfiniteBombs;
        f.maxPower = MaxPower;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Pickup) | (1u << HitBox::Ground);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xC3ED, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
