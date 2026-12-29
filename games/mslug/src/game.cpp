// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Metal Slug: Super Vehicle-001 (1996, Nazca): facts for the run-and-gun toolkit (runtime/runngun.h).
//
// Work RAM notes (found from RAM logs and the game's 68000 code; the routine that says so in brackets):
//   0x106E92 (u16)  : the mission's clock, binary, counts down from 60 (001B4C sets it, 001BFC takes one)
//   0x106E94 / 9C   : P1 / P2 score, eight bytes of a digit each (051914 adds to them)
//   0x106ECE (u8)   : the scene: 0..5 the missions' places (001922 on), more for How to play and the rest
//   0x106ED0 (u8)   : the mission, 0..5 (001482 starts it from the table at 000C0A, 001554 goes to the next)
//   0x106ED3 (u8)   : 1 while the mission is being played (0xFF as it is made), 0 as its boss goes down (0018C0; 001B88 holds the clock)
//   0x10FDAF (u8)   : the BIOS's mode: 2 = a game, 1 = the attract show
//   0x10FDB6 / B7   : P1 / P2: 1 playing, 2 at the continue screen, 3 over
// Objects are 0xA0 bytes, in one ring by the long at +8, sorted by the byte at +0x10:
//   0x100300 / 3A0  : P1 / P2's status: +0x77 (u8) lives, the one being played among them (02598A takes one)
//   0x100440 / 4E0  : P1 / P2's soldier: +0x80 (u8) grenades (032FCE), +0x82 (u16) the weapon's shots (032FBA)
//   0x100580        : the Slug: +0x66 (u16) its armour, 0x30 full (02A2BA), +0x90 (u8) its cannon's shells (02A2AC)
//   0x100800 / 8A0  : where the two lists of things the players' shots can hit begin (0284C2, 028518), each until the
//                     byte at +0x10 changes
//   in each: +0x13 bit 3 already hit, +0x22 / +0x24 (s16) x and y (y upwards, 0x1F0 the picture's top: 028930),
//            +0x3A bits 0 and 1 turned left-right and upside down, +0x45 (u8) frames it cannot be hurt for,
//            +0x48 its hurt boxes, +0x4C its attacks (-1: none)
// The collision test (0283D8, called by each attacker for itself, A6) goes through the attacker's list: 0x50 bytes each,
//   +0 whom it can hit (0 both players and the Slug, 1 P1, 2 P2, 3 and 4 the two lists; 0xFF the end), +5 4 for a box
//   and 0 for a point, +0xA its x0, x1, y0, y1. The hurt lists (028576) are 0x50 bytes each too, a long of -1 the end,
//   their box at +0xA as well
// What is tested of a player besides: touch boxes (+0x60: 0x80, then the box at +6), each solid thing's for itself against
//   the soldiers' and the Slug's (028998); and whether the spot a soldier stands on is in a thing's zone: to take an item
//   or get into the Slug (03EF5C), or to set something off, an enemy's attack or the knife for the gun (05E260)
// Each mission runs a script of its scenery and its camera's limits (0x10815C where it is; 04380C reads it, an opcode and
//   its operands): opcode 6 waits for a test, of the camera's place or of a fight being over (0x10E39A, 0x106E88), 2 for
//   the next frame. The enemies' waves are a script too, by how far the mission has gone (0x106F5C), read by the object
//   at 0x100800 (044368): it can hold the camera (0x108179) until they are beaten. The camera: 0x106F50 x and 0x106F54 y
//   (16.16), moved by D0 and D1 at 0437F0, 8 dots a frame at most, within 0x108168 to 0x10816E. What comes into a mission is a list by the camera's x (0969C2: 0x14 bytes each, x at +2)
//   0x10FD97 / 9D  : the buttons P1 / P2 has just pressed (the BIOS's: bit 7 D, which the game has no use for)
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "planes.h"
#include "saturn.h"
#include "songs.h"

#include <algorithm>
#include <iterator>

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    constexpr uint32_t kClock = 0x106E92, kScore1 = 0x106E94;
    constexpr uint32_t kScene = 0x106ECE, kMission = 0x106ED0, kMissionOn = 0x106ED3;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayer1 = 0x10FDB6, kBiosPlayer2 = 0x10FDB7;
    constexpr uint32_t kStatus[2] = {0x100300, 0x1003A0}, kSoldier[2] = {0x100440, 0x1004E0}, kSlug = 0x100580;
    constexpr uint32_t kTargets = 0x100800, kTargets2 = 0x1008A0, kObjectsEnd = 0x100940;
    constexpr uint32_t kCameraX = 0x106F50, kCameraY = 0x106F54, kScript = 0x10815C, kLowestY = 0x10816A, kClockHeld = 0x10E39C;
    constexpr uint32_t kPlanes[] = {0x106F6C, 0x107FE8, 0x108064, 0x1080E0}; // the ground's, and three behind (planes.h)
    constexpr int kMissions = 6, kFullClock = 60, kFullArmour = 0x30, kFullGrenades = 10;

    // 00146C: a new game has chosen its mission (051696) and is about to begin it
    constexpr uint32_t kFirstMissionPc = 0x00146C;
    // 0283D8: an object (A6) tests its attacks
    constexpr uint32_t kTestAttacksPc = 0x0283D8;
    // 028618: an attack (A6) has landed on something (A1); 0286D4: the end of it for one that cannot be hurt just now
    constexpr uint32_t kLandedPc = 0x028618, kNotHurtPc = 0x0286D4;

    // 028998: something solid (A6) tests its touch box; 03EF5C: something (A6) tests whether a soldier (A0) is there to take
    // it (A1: how far left of it, how wide, how far below, how high); 05E260: whether one (A0) is in its zone (A1: a box)
    constexpr uint32_t kTestTouchPc = 0x028998, kTestPickupPc = 0x03EF5C, kTestZonePc = 0x05E260;

    // 032AA0: a soldier (A6) has been given what a life begins with (the pistol, ten grenades)
    constexpr uint32_t kNewLifePc = 0x032AA0;
    // 0259B8: a player's status (A6) is about to bring their soldier in
    constexpr uint32_t kSoldierEntersPc = 0x0259B8;
    // 0437F0: how far the camera is to move is in D0 and D1; 043AA8: a test its script waits for has been made (D0 0: go
    // on); 0969FE: something (A1) is about to come into the mission, 096A04 the next
    constexpr uint32_t kMoveCameraPc = 0x0437F0, kGatePc = 0x043AA8, kArrivalPc = 0x0969FE, kNextArrivalPc = 0x096A04;
    // 0443C0: the next of the script of waves (A1) is about to be done
    constexpr uint32_t kWavePc = 0x0443C0;
    // 085A9E: whether a soldier is on the next ledge of the third mission's climb (the carry flag)
    constexpr uint32_t kLedgePc = 0x085A9E;
    // What the parts of the lift in the third mission's climb do
    constexpr uint32_t kLiftFrom = 0x085200, kLiftTo = 0x085778;
    // A weapon's shots when picked up, by its number, four bytes each from 0329D4 (0 the pistol)
    constexpr uint32_t kWeaponShots = 0x0329D6;
    // What the Slug is doing when it is free to be brought in (02ACFC), and its coming down from the sky (02AF64)
    constexpr uint32_t kSlugFree = 0x400, kSlugGone = 0x52A, kSlugWreck = 0x02AE3E, kSlugDrops = 0x02AF64;

    // Where each scene's checkpoints and its boss are, as the camera's place (y -1: wherever it is). By the scene, not the
    // mission: the third mission is scene 3 and the fourth scene 2
    struct Place {
        int x, y;
    };
    constexpr int kPlaces = 4;
    constexpr Place kPlace[kMissions][kPlaces] = {
        {{0x5C0, -1}, {0x8C0, -1}, {0xC00, -1}, {0xE00, -1}},
        {{0x4A0, -1}, {0x840, -1}, {0xB20, -1}, {0xDC0, -1}},
        {{0x300, -1}, {0x680, -1}, {0xA00, -1}, {0xC80, -1}},
        {{0x000, 0x230}, {0x160, -1}, {0x480, -1}, {0x880, -1}},
        {{0x200, -1}, {0x640, -1}, {0x9C0, -1}, {0xE00, -1}},
        {{0x480, -1}, {0x600, -1}, {0xB80, -1}, {0xD00, -1}},
    };

    bool Playing(const Board &b, int side) {
        return Byte(b, side ? kBiosPlayer2 : kBiosPlayer1) == 1;
    }
    bool InGame(const Board &b) {
        const uint8_t one = Byte(b, kBiosPlayer1), two = Byte(b, kBiosPlayer2);
        return b.l.cartVectors && b.frame >= 800 && Byte(b, kBiosMode) == 2 && (one == 1 || one == 2 || two == 1 || two == 2);
    }
    bool InStage(const Board &b) {
        return InGame(b) && Byte(b, kScene) < kMissions && Byte(b, kMission) < kMissions && Byte(b, kMissionOn) == 1;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Byte(b, kMission) : -1;
    }

    bool FirstMission(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = runngun::TargetStage(b);
        if (want >= 0 && want < kMissions && Byte(b, kBiosMode) == 2) {
            SetByte(b, kMission, static_cast<uint8_t>(want));
        }
        return false;
    }

    // Invincibility: an attack that lands on a soldier or the Slug ends as it does on one that has just come back to
    // life (028624), without the flashing that goes with the game's own count of those frames
    bool Landed(M68K &c) {
        const uint32_t victim = c.a[1];
        if (!runngun::Protected(static_cast<Board &>(c.bus)) || (victim != kSoldier[0] && victim != kSoldier[1] && victim != kSlug)) {
            return false;
        }
        c.a[0] -= 0xA;
        c.a[2] -= 0xA;
        c.pc = kNotHurtPc;
        return true;
    }

    // A byte of the cartridge as the 68000 sees it (the second megabyte at 200000)
    uint8_t Rom(const Board &b, uint32_t address) {
        const size_t at = address >= 0x200000 ? address - 0x100000 : address;
        return at < b.program.size() ? b.program[at] : 0xFF;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }
    bool IsRom(uint32_t address) {
        return (address >= 0x400 && address < 0x100000) || (address >= 0x200000 && address < 0x300000);
    }

    // ---- Checkpoints: the mission's own script is run on, with the camera as fast as the game ever moves it ----
    bool AtPlace(const Board &b, int point) {
        const int mission = InStage(b) ? Byte(b, kScene) : -1;
        if (mission < 0 || point < 0 || point >= kPlaces) {
            return true;
        }
        const Place &to = kPlace[mission][point];
        return Word(b, kCameraX) >= to.x && (to.y < 0 || Word(b, kCameraY) == to.y);
    }
    // The place being run on to, or null
    const Place *Going(const Board &b) {
        const int point = runngun::SkippingTo(b), mission = InStage(b) ? Byte(b, kScene) : -1;
        return point >= 0 && point < kPlaces && mission >= 0 ? &kPlace[mission][point] : nullptr;
    }
    // The test the script waits for: compares the camera's x or y (cmpi.w #n, 106F50 or 106F54), or something else
    enum class Waits { No, ForX, ForY, ForFight };
    Waits Waiting(const Board &b, int &value) {
        const uint32_t at = Long(b, kScript);
        if (RomWord(b, at) != 6) {
            return Waits::No;
        }
        value = RomWord(b, at + 4);
        const uint32_t what = static_cast<uint32_t>(RomWord(b, at + 6)) << 16 | static_cast<uint16_t>(RomWord(b, at + 8));
        return RomWord(b, at + 2) != 0x0C79 ? Waits::ForFight : what == kCameraX ? Waits::ForX : what == kCameraY ? Waits::ForY : Waits::ForFight;
    }
    bool MoveCamera(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const Place *to = Going(b);
        if (!to) {
            return false;
        }
        const int x = Word(b, kCameraX), y = Word(b, kCameraY);
        int value = 0, toX = std::max(x, to->x), toY = y;
        const Waits waits = Waiting(b, value);
        if (waits == Waits::ForX) {
            toX = std::min(toX, value);
        } else if (waits == Waits::ForY) {
            toX = x;
            toY = to->y >= 0 && (to->y - y) * (to->y - value) <= 0 ? to->y : value;
        } else if (to->y >= 0) {
            toY = to->y;
        }
        SetByte(b, kClockHeld, 0); // (the last mission's sea: set before it, and cleared by the boats on it)
        // The lift of the third mission's climb would wait for its riders for ever, and hold every fight after it: once
        // well behind it goes, as the game has things go (000518). All else sees to itself
        uint32_t object = Long(b, kTargets + 8);
        for (int n = 0; n < 250 && (object >> 16) == 0x10 && object != kObjectsEnd; n++, object = Long(b, object + 8)) {
            const uint32_t doing = Long(b, object);
            if (doing >= kLiftFrom && doing < kLiftTo && SWord(b, object + 0x22) < -0x100) {
                SetWord(b, object, 0);
                SetWord(b, object + 2, 0x518);
            }
        }
        const auto step = [](int by) { return static_cast<uint32_t>(std::clamp(by, -8, 8)) << 16; };
        c.d[0] = step(toX - x);
        c.d[1] = step(toY - y);
        return false;
    }
    // The soldiers wait for the camera to be there, and then come in as they do where a mission begins or a life is lost,
    // at the place the game keeps for it (04CAC4)
    bool SoldierEnters(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (!runngun::PointAhead(b) || Byte(b, kBiosMode) != 2 || Byte(b, kScene) >= kMissions) {
            return false;
        }
        Return(c);
        return true;
    }
    // A fight on the way there is over before it begins
    bool Gate(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        int value = 0;
        if (Going(b) && Waiting(b, value) == Waits::ForFight) {
            c.d[0] &= ~0xFFu;
        }
        return false;
    }
    // The third mission's climb: what raises the camera's limits ledge by ledge (A6) as the soldiers get there does so
    // for the camera alone
    bool Ledge(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const Place *to = Going(b);
        if (to) { // (one ledge at a time: the test passes by itself with no soldier about)
            c.flagC = Word(b, kCameraY) <= Word(b, kLowestY) && (to->y < 0 || Word(b, kLowestY) > to->y + 0x10);
        }
        return false;
    }
    // The waves on the way: their script (A1) brings in enemies, and scenery and prisoners too (0 to 4, 10 and 11), and
    // holds the camera (5) until some are beaten (7) and it lets go (8). Where its entry at `at` ends, as 0446B6 has it
    uint32_t AfterWave(const Board &b, uint32_t at, int depth = 0) {
        const int kind = Rom(b, at);
        if (depth > 16) {
            return at + 4;
        }
        if (kind == 0) {
            return at + 0x12;
        }
        if (kind == 2 || kind == 3) { // (a list, to an entry 13 or 14)
            for (at += 4; Rom(b, at) != kind + 11 && Rom(b, at) < 12;) {
                at = AfterWave(b, at, depth + 1);
            }
            return at + 2;
        }
        const int within = kind == 1 ? 1 : kind == 4 || kind == 10 ? 2 : kind == 11 ? 3 : 0;
        at += kind == 1 ? 0xA : within ? 6 : 4;
        for (int n = 0; n < within; n++) {
            at = AfterWave(b, at, depth + 1);
        }
        return at;
    }
    // Only what is still in sight at the end comes in (and all of a climb, whose ledges are among it), and no hold
    bool Wave(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const Place *to = Going(b);
        const int kind = Rom(b, c.a[1]);
        int value = 0;
        if (!to || kind > 11) {
            return false;
        }
        if (kind == 5) {
            uint32_t at = c.a[1];
            for (int n = 0; n < 500 && Rom(b, at) != 8 && Rom(b, at) < 12; n++) {
                at = AfterWave(b, at);
            }
            c.a[1] = Rom(b, at) == 8 ? at + 4 : at;
            Return(c);
            return true;
        }
        if (to->x - Word(b, kCameraX) < 0x140 || Waiting(b, value) == Waits::ForY) {
            return false;
        }
        c.a[1] = AfterWave(b, c.a[1]);
        Return(c);
        return true;
    }
    // What would be behind the player by then does not come
    bool Arrival(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const Place *to = Going(b);
        if (!to || RomWord(b, c.a[1] + 2) >= to->x) {
            return false;
        }
        c.pc = kNextArrivalPc;
        return true;
    }

    // ---- Loadout ----
    bool NewLife(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int weapon = runngun::StartWeapon(b) + 1;
        if (weapon > 0 && Byte(b, kBiosMode) == 2 && (c.a[6] == kSoldier[0] || c.a[6] == kSoldier[1])) {
            SetByte(b, c.a[6] + 0x71, static_cast<uint8_t>(weapon));
            SetWord(b, c.a[6] + 0x82, static_cast<uint16_t>(RomWord(b, kWeaponShots + static_cast<uint32_t>(weapon) * 4)));
        }
        return false;
    }
    void InfiniteAmmo(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t weapon = Byte(b, kSoldier[side] + 0x71);
            if (InStage(b) && Playing(b, side) && weapon >= 1 && weapon <= 4) {
                const int full = RomWord(b, kWeaponShots + weapon * 4);
                if (SWord(b, kSoldier[side] + 0x82) < full) {
                    SetWord(b, kSoldier[side] + 0x82, static_cast<uint16_t>(full));
                }
            }
        }
    }
    bool AsksForSlug(const Board &b, int side) {
        return Playing(b, side) && (Byte(b, side ? 0x10FD9D : 0x10FD97) & 0x80) != 0;
    }
    // As 02AE50 has it brought in: from the top of the picture, above the player
    void CallSlug(Board &b, int side) {
        const uint32_t doing = Long(b, kSlug);
        if (doing != kSlugFree && doing != kSlugGone && doing != kSlugWreck && doing != 0xFFFFFFFF) {
            return;
        }
        SetWord(b, kSlug, kSlugDrops >> 16);
        SetWord(b, kSlug + 2, kSlugDrops & 0xFFFF);
        SetWord(b, kSlug + 0x22, static_cast<uint16_t>(std::clamp<int>(SWord(b, kSoldier[side] + 0x22) + 0x30, 0x30, 0x110)));
        SetWord(b, kSlug + 0x24, 0x200);
        SetWord(b, kSlug + 0x82, 0x200);
        SetWord(b, kSlug + 0x38, 0);
        SetByte(b, kSlug + 0x3A, 0);
    }

    void InfiniteArmour(Board &b) {
        if (InStage(b) && SWord(b, kSlug + 0x66) > 0 && SWord(b, kSlug + 0x66) < kFullArmour) {
            SetWord(b, kSlug + 0x66, kFullArmour);
        }
    }
    void InfiniteLives(Board &b) {
        for (int side = 0; side < 2; side++) {
            if (InStage(b) && Playing(b, side) && Byte(b, kStatus[side] + 0x77) < 3) {
                SetByte(b, kStatus[side] + 0x77, 3);
            }
        }
    }
    void InfiniteGrenades(Board &b) {
        if (!InStage(b)) {
            return;
        }
        for (int side = 0; side < 2; side++) {
            if (Playing(b, side) && Byte(b, kSoldier[side] + 0x80) < kFullGrenades) {
                SetByte(b, kSoldier[side] + 0x80, kFullGrenades);
            }
        }
        if (SWord(b, kSlug + 0x66) > 0 && Byte(b, kSlug + 0x90) < kFullGrenades) {
            SetByte(b, kSlug + 0x90, kFullGrenades);
        }
    }
    void InfiniteTime(Board &b) {
        if (InStage(b) && SWord(b, kClock) > 0 && SWord(b, kClock) < kFullClock) {
            SetWord(b, kClock, kFullClock);
        }
    }

    // ---- Hit boxes ----
    // The box x0 to x1, y0 to y1 (y upwards) from where the object is
    void PushAt(const Board &b, uint32_t object, int x0, int x1, int y0, int y1, HitBox::Kind kind, std::vector<HitBox> &out) {
        const int x = SWord(b, object + 0x22), y = 0x1F0 - SWord(b, object + 0x24);
        const HitBox made{static_cast<float>(x + x0), static_cast<float>(y - y1), static_cast<float>(x + x1 + 1),
                          static_cast<float>(y - y0 + 1), kind, 2};
        if (made.x1 > 0 && made.x0 < 320 && made.y1 > 0 && made.y0 < 224 && made.x1 > made.x0 && made.y1 > made.y0) {
            out.push_back(made);
        }
    }
    // The box at `box` (x0, x1, y0, y1) of the object, as 02876E places it; a point (028886) shown as 3 dots square
    void PushBox(const Board &b, uint32_t object, uint32_t box, bool point, HitBox::Kind kind, std::vector<HitBox> &out) {
        int x0 = RomWord(b, box), x1 = RomWord(b, box + 2), y0 = RomWord(b, box + 4), y1 = RomWord(b, box + 6);
        if (point) {
            x1 = x0 + 1, x0 -= 1, y1 = y0 + 1, y0 -= 1;
        } else {
            const uint8_t turned = Byte(b, object + 0x3A);
            if (turned & 1) {
                std::swap(x0, x1);
                x0 = -x0, x1 = -x1;
            }
            if (turned & 2) {
                std::swap(y0, y1);
                y0 = -y0, y1 = -y1;
            }
        }
        PushAt(b, object, x0, x1, y0, y1, kind, out);
    }
    void PushTouch(const Board &b, uint32_t object, std::vector<HitBox> &out) {
        const uint32_t at = Long(b, object + 0x60);
        if (IsRom(at) && Rom(b, at) == 0x80) {
            PushBox(b, object, at + 6, false, HitBox::Touch, out);
        }
    }
    void PushHurt(const Board &b, uint32_t object, HitBox::Kind kind, std::vector<HitBox> &out) {
        const uint32_t list = Long(b, object + 0x48);
        if (!IsRom(list) || (Byte(b, object + 0x13) & 8)) {
            return;
        }
        for (uint32_t at = list, n = 0; n < 16 && (RomWord(b, at) != -1 || RomWord(b, at + 2) != -1); at += 0x50, n++) {
            PushBox(b, object, at + 0xA, false, kind, out);
        }
    }
    void PushAttacks(const Board &b, uint32_t object, std::vector<HitBox> &out) {
        const uint32_t list = Long(b, object + 0x4C);
        if (!IsRom(list)) {
            return;
        }
        for (uint32_t at = list, n = 0; n < 16 && Rom(b, at) < 5; at += 0x50, n++) {
            PushBox(b, object, at + 0xA, Rom(b, at + 5) == 0, Rom(b, at) >= 3 ? HitBox::Shot : HitBox::Bullet, out);
        }
    }
    void PushTargets(const Board &b, uint32_t head, HitBox::Kind kind, std::vector<HitBox> &out) {
        const uint8_t order = Byte(b, head + 0x10);
        uint32_t object = Long(b, head + 8);
        for (int n = 0; n < 200 && (object >> 16) == 0x10 && order < Byte(b, object + 0x10); n++, object = Long(b, object + 8)) {
            PushHurt(b, object, kind, out);
        }
    }

    // The attacks, touch boxes and zones tested in each of the last frames, where they were then (a shot that has landed
    // is gone when the frame ends), by the frame's number as the board counts it after it
    struct Tested {
        uint64_t frame = 0;
        std::vector<HitBox> boxes; // (the attacks)
        struct Near {
            uint32_t object;
            HitBox box;
        };
        std::vector<Near> near; // (the touch boxes and zones)
    } g_tested[4];
    // (before each frame: one run again, by run-ahead or online, is tested anew)
    void NothingTested(const Board &b) {
        Tested &t = g_tested[(b.frame + 1) % std::size(g_tested)];
        t.frame = b.frame + 1;
        t.boxes.clear();
        t.near.clear();
    }
    Tested &TestedNow(const Board &b) {
        return g_tested[(b.frame + 1) % std::size(g_tested)];
    }
    bool TestAttacks(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        PushAttacks(b, c.a[6], TestedNow(b).boxes);
        return false;
    }
    // (what was pushed, if anything, kept once: a thing tests for each soldier)
    void KeepNear(const Board &b, uint32_t object, const std::vector<HitBox> &pushed) {
        std::vector<Tested::Near> &near = TestedNow(b).near;
        for (const HitBox &made : pushed) {
            if (std::none_of(near.begin(), near.end(), [&](const Tested::Near &n) {
                    return n.object == object && n.box.kind == made.kind && n.box.x0 == made.x0 && n.box.y0 == made.y0 &&
                           n.box.x1 == made.x1 && n.box.y1 == made.y1;
                })) {
                near.push_back({object, made});
            }
        }
    }
    bool TestTouch(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        std::vector<HitBox> pushed;
        PushTouch(b, c.a[6], pushed);
        KeepNear(b, c.a[6], pushed);
        return false;
    }
    bool TestPickup(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        std::vector<HitBox> pushed;
        const int left = RomWord(b, c.a[1]), wide = RomWord(b, c.a[1] + 2), below = RomWord(b, c.a[1] + 4), high = RomWord(b, c.a[1] + 6);
        PushAt(b, c.a[6], -left, wide - left - 1, -below, high - below - 1, HitBox::Pickup, pushed);
        KeepNear(b, c.a[6], pushed);
        return false;
    }
    bool TestZone(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        std::vector<HitBox> pushed;
        if (IsRom(c.a[1])) {
            PushBox(b, c.a[6], c.a[1], false, HitBox::Zone, pushed);
        }
        KeepNear(b, c.a[6], pushed);
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        PushTargets(b, kTargets2, HitBox::Ground, out);
        PushTargets(b, kTargets, HitBox::Body, out);
        for (int side = 0; side < 2; side++) {
            if (Playing(b, side) && Byte(b, kSoldier[side] + 0x45) == 0) {
                PushHurt(b, kSoldier[side], HitBox::Ship, out);
            }
            if (Playing(b, side)) {
                PushTouch(b, kSoldier[side], out);
            }
        }
        PushHurt(b, kSlug, HitBox::Ship, out);
        PushTouch(b, kSlug, out);
        const Tested &t = g_tested[b.frame % std::size(g_tested)];
        if (t.frame == b.frame) {
            out.insert(out.end(), t.boxes.begin(), t.boxes.end());
            for (const Tested::Near &n : t.near) {
                out.push_back(n.box);
            }
            // (items and the Slug's hatch are tested every other frame: what the last frame tested and this one did not
            // stays, not to blink)
            const Tested &last = g_tested[(b.frame - 1) % std::size(g_tested)];
            for (const Tested::Near &n : last.near) {
                if (last.frame + 1 == b.frame && std::none_of(t.near.begin(), t.near.end(), [&](const Tested::Near &now) {
                        return now.object == n.object && now.box.kind == n.box.kind;
                    })) {
                    out.push_back(n.box);
                }
            }
        }
        // (the spot the zones are tested with, over them)
        for (int side = 0; side < 2; side++) {
            if (Playing(b, side)) {
                PushAt(b, kSoldier[side], -1, 1, -1, 1, HitBox::Pickup, out);
            }
        }
    }

    // From power-on to a mission's beginning, or (stage -1, Score attack) to player 1's game begun: a coin and Start at
    // the title, then A past How to play
    int UnseenTo(Board &b, int stage, bool /*toBoss*/) {
        if (b.frame >= 3000 || (stage < 0 ? b.frame >= 900 && InGame(b) : InStage(b))) {
            return -1;
        }
        if (b.frame < 900) {
            return 0;
        }
        const uint64_t t = (b.frame - 900) % 60;
        if (!InGame(b)) {
            // (a coin only where one is needed: the board's free play off. Score attack's is its only credit)
            return t < 4 && (b.dips & 0x40u) && (stage >= 0 || b.frame < 960) ? kUnseenCoin : t >= 30 && t < 34 ? kUnseenStart : 0;
        }
        return t % 30 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    uint32_t Score(const Board &b) {
        uint32_t score = 0;
        for (uint32_t i = 0; InGame(b) && i < 8; i++) {
            score = score * 10 + std::min<uint32_t>(Byte(b, kScore1 + i), 9);
        }
        return score;
    }

    runngun::Facts Facts() {
        runngun::Facts f;
        f.stages = {"Mission 1", "Mission 2", "Mission 3", "Mission 4", "Mission 5", "Final Mission"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kFirstMissionPc, "first mission", FirstMission);
                AddHook(kTestAttacksPc, "attacks tested", TestAttacks);
                AddHook(kTestTouchPc, "touch tested", TestTouch);
                AddHook(kTestPickupPc, "pickup tested", TestPickup);
                AddHook(kTestZonePc, "zone tested", TestZone);
                AddHook(kLandedPc, "attack landed", Landed);
                AddHook(kMoveCameraPc, "camera moves", MoveCamera);
                AddHook(kSoldierEntersPc, "soldier enters", SoldierEnters);
                AddHook(kGatePc, "script waits", Gate);
                AddHook(kLedgePc, "ledge", Ledge);
                AddHook(kWavePc, "wave", Wave);
                AddHook(kArrivalPc, "arrival", Arrival);
                AddHook(kNewLifePc, "new life", NewLife);
            }
        };
        f.stage = CurrentStage;
        f.scenery = [](Board &b) {
            if (!nazca::FillsPicture(b, kPlanes[0])) {
                return false;
            }
            b.video.beforeScene = [](void *board) { nazca::PlaceColumns(*static_cast<Board *>(board), kPlanes); };
            b.video.beforeSceneOf = &b;
            return true;
        };
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.points = {"Checkpoint 1", "Checkpoint 2", "Checkpoint 3", "Boss"};
        f.atPoint = AtPlace;
        f.weapons = {"Rocket Launcher", "Flame Shot", "Shotgun", "Heavy Machine Gun"};
        f.infiniteAmmo = InfiniteAmmo;
        f.vehicle = "Slug";
        f.vehicleButton = "D";
        f.asks = AsksForSlug;
        f.callVehicle = CallSlug;
        f.invincible = [](Board &, bool) {}; // (Landed asks runngun::Protected)
        f.infiniteHealth = InfiniteArmour;
        f.infiniteLives = InfiniteLives;
        f.infiniteBombs = InfiniteGrenades;
        f.infiniteTime = InfiniteTime;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) | (1u << HitBox::Ground) |
                     (1u << HitBox::Touch) | (1u << HitBox::Pickup) | (1u << HitBox::Zone);
        f.score = Score;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        // (the shared words speak of a ship and of health: here they are a soldier and the Slug)
        const auto say = [&g](const char *name, const char *title, const char *description) {
            for (recomp::FeatureInfo &info : g.features) {
                if (info.name == name) {
                    info.title = title;
                    info.description = description;
                }
            }
        };
        say("infinite_health", "Infinite Slug armour", "The Slug never breaks down: its armour is full again after every hit.");
        say("infinite_bombs", "Infinite grenades", "Grenades, and the Slug's cannon shells, are refilled as they are used.");
        say("hit_box_ship", "Player", "Where a soldier, and the Slug, can be hit.");
        say("hit_box_bullet", "Enemy attacks", "Enemy fire, blasts and blades, on the frames they can hit.");
        say("hit_box_body", "Enemies", "Enemies and whatever else your shots can hit (prisoners' ropes and barrels too).");
        say("hit_box_shot", "Player attacks", "Your shots, grenades, blasts and knife, as the game tests them.");
        say("hit_box_ground", "Scenery", "Parts of the scenery your shots can break.");
        say("hit_box_touch", "Touch boxes", "The bodies of soldiers, the Slug and solid things, that push or stop one another.");
        say("hit_box_pickup", "Pickups", "Where an item is taken and the Slug is got into, and the spot on each soldier that must be in it.");
        say("hit_box_zone", "Trigger zones", "Where that spot sets something off: an enemy's attack, or your knife in place of the gun.");
        static const auto before = g.beforeFrame;
        g.beforeFrame = [](Board &b, const std::vector<int> &values) {
            NothingTested(b);
            before(b, values);
        };
        // (its sound program's table at 815F has 13 pieces of music, commands 20 to 2C, and then other data)
        g.soundtrack = {Soundtrack::Driver::Nazca, 0x0084, 0, 0, 0x2D, 0x06, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Sega Saturn version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
