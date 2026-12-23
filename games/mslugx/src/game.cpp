// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Metal Slug X: Super Vehicle-001 (1999, SNK): facts for the run-and-gun toolkit (runtime/runngun.h). Metal Slug 2's
// engine (games/mslug2) remade: its objects 8 bytes longer and their fields moved, its work RAM laid out anew, and some
// 160 checks of the cartridge's protection chip (machine/neogeo_cart.cpp MslugxRead) put through its code.
//
// Work RAM notes (found from RAM logs and the game's 68000 code beside Metal Slug 2's; the routine that says so in
// brackets):
//   A5 = 0x108000 throughout
//   Objects are 0xB0 bytes from 0x1010A4, in one ring by the long at +8
//   0x101204 / 2B4  : P1 / P2's status: +0x84 (u8) lives (shown as 1UP=)
//   0x101364        : the mission's object: +0x7A (u16) the clock, seconds in the high byte, 2/256 off a frame (01876A),
//                     set at the mission's start (019130); playing the mission while its routine is 0186A0
//   0x1014C4 / 574  : P1 / P2's soldier: +0x70 (u16) the side, +0x93 (u8) its body (3 a mummy), +0x94 (u8) holding a weapon
//   0x10C2F4 (u16)  : the mission, 0..5 (017F2A sets it from the level number at 0x10C2FC)
//   0x10C608 / 62C  : P1 / P2's vehicle: its address's low word while riding; +0x18 (u16) armour, +0x1F (u8) shells
//   0x10C718        : the soldiers' arms, by side: +6 the weapon (0xFF the pistol), +8 grenades, +0xC (u16) the weapon's
//                     shots (0C0928 gives a weapon: its kind from the table at 0C08A8, its shots from 0C08B8)
//   0x10F000 (u8)   : the developers' switches: bit 7 nothing hurts the soldiers (0AE288, 0C3684, 093722, 094902)
//   0x10FDAF (u8)   : the BIOS's mode: 2 = a game, 1 = the attract show
//   0x10FDB6 / B7   : P1 / P2: 1 playing, 2 at the continue screen, 3 over
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "../../mslug2/src/planes.h"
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

    constexpr uint32_t kMissionObject = 0x101364, kClock = 0x1013DE, kMission = 0x10C2F4;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayer1 = 0x10FDB6, kBiosPlayer2 = 0x10FDB7;
    constexpr uint32_t kStatus[2] = {0x101204, 0x1012B4}, kSoldier[2] = {0x1014C4, 0x101574};
    constexpr uint32_t kArms = 0x10C718, kScore1 = 0x10C46A, kVehicle[2] = {0x10C608, 0x10C62C};
    constexpr int kMissions = 6, kFullClock = 60, kFullArmour = 0x30, kFullShells = 10, kFullGrenades = 10, kFullLives = 2;

    // 0186A0: the mission's object while the mission is played
    constexpr uint32_t kPlaying = 0x0186A0;
    // 016B9E: a new game's first level is about to be set from D0 (017F20)
    constexpr uint32_t kFirstMissionPc = 0x016B9E;
    // 0C1108: a soldier (A6) coming in has been given what a life begins with (0C0E6E: ten grenades; 0C0EAA: the pistol)
    constexpr uint32_t kNewLifePc = 0x0C1108;
    // The shots a weapon comes with, a word each by its number; and a byte each the game keeps beside the weapon
    constexpr uint32_t kWeaponShots = 0x0C08B8, kWeaponKind = 0x0C08A8;
    // The weapons a player may begin with, by the game's numbers (Facts::weapons in the same order; each seen fired, its
    // voice from the table at 0C08F8: 2-6 Metal Slug 2's five, 12-15 the four this game adds. 7-11 are the first five again
    // with other shots, 1 a pistol)
    constexpr int kWeaponNumbers[] = {2, 3, 4, 5, 6, 12, 13, 14, 15};

    bool Playing(const Board &b, int side) {
        return Byte(b, side ? kBiosPlayer2 : kBiosPlayer1) == 1;
    }
    bool InGame(const Board &b) {
        const uint8_t one = Byte(b, kBiosPlayer1), two = Byte(b, kBiosPlayer2);
        return b.l.cartVectors && b.frame >= 1000 && Byte(b, kBiosMode) == 2 && (one == 1 || one == 2 || two == 1 || two == 2);
    }
    bool InStage(const Board &b) {
        return InGame(b) && Word(b, kMission) < kMissions && Long(b, kMissionObject) == kPlaying;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Word(b, kMission) : -1;
    }

    // A byte of the cartridge as the 68000 sees it now (the second program's bank at 200000)
    uint8_t Rom(const Board &b, uint32_t address) {
        const size_t at = address >= 0x200000 && address < 0x300000 ? b.l.bankBase + (address & 0xFFFFF) : address;
        return address < 0x100000 || (address >= 0x200000 && address < 0x300000) ? (at < b.program.size() ? b.program[at] : 0xFF) : 0xFF;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }

    bool IsRom(uint32_t address) {
        return (address >= 0x400 && address < 0x100000) || (address >= 0x200000 && address < 0x300000);
    }

    // ---- Hit boxes ----
    // The collision test (0049E8, an attacker A6 testing a box of its own, A0): the box is x, y, width, height from where the
    // object is (+0x3C, +0x40: the picture's x, and y upwards from 0x1F0 its top), turned by +0x15's bits 0 and 1; +0xA a
    // list of the kinds it can hit (a long each, its high word the kind: 0 the players, else all else; negative the end).
    // What can be hit is in one of two tables (0x1063E4, 0x106596; the byte at 0x1063E2 says which is being tested
    // against, 0046F4 swaps them each frame): up to 64 things, a long each from +0, their number at +0x100, then masks of
    // the slots by column, row and kind (004C24 puts a thing in from its hurt boxes). A thing's hurt boxes are a list at
    // +0x50: from +2 8 bytes each as the attack's, a word of 0x8000 the end
    constexpr uint32_t kTestAttackPc = 0x0049E8;
    // An item is taken when its box (A0, x, y, width and height from where it is, never turned) meets a soldier's (the same
    // as where the soldier is hit, kept at 0x10C5EC): 08C0CC, past the item's own reasons not to (08C0E6)
    constexpr uint32_t kTestPickupPc = 0x08C0E6;
    constexpr uint32_t kTargetTables[2] = {0x1063E4, 0x106596};

    void PushAt(const Board &b, uint32_t object, int x, int y, int w, int h, HitBox::Kind kind, std::vector<HitBox> &out) {
        const uint8_t turned = Byte(b, object + 0x15);
        if (turned & 1) {
            x = -(x + w);
        }
        if (turned & 2) {
            y = -(y + h);
        }
        const int left = SWord(b, object + 0x3C) + x, bottom = SWord(b, object + 0x40) + y;
        const HitBox made{static_cast<float>(left), static_cast<float>(0x1F0 - (bottom + h)), static_cast<float>(left + w),
                          static_cast<float>(0x1F0 - bottom), kind, 2};
        if (made.x1 > 0 && made.x0 < 320 && made.y1 > 0 && made.y0 < 224 && made.x1 > made.x0 && made.y1 > made.y0) {
            out.push_back(made);
        }
    }
    void PushHurt(const Board &b, uint32_t object, std::vector<HitBox> &out) {
        const uint32_t list = Long(b, object + 0x50);
        if (!IsRom(list)) {
            return;
        }
        // (a soldier, or the vehicle one rides, is the player's: its address's low word kept for the rider)
        const auto low = static_cast<uint16_t>(object);
        const bool player = object == kSoldier[0] || object == kSoldier[1] || (low && (Word(b, kVehicle[0]) == low || Word(b, kVehicle[1]) == low));
        const HitBox::Kind kind = player ? HitBox::Ship : HitBox::Body;
        for (uint32_t at = list + 2, n = 0; n < 16 && RomWord(b, at) != -0x8000; at += 8, n++) {
            PushAt(b, object, RomWord(b, at), RomWord(b, at + 2), RomWord(b, at + 4), RomWord(b, at + 6), kind, out);
        }
    }

    // The attacks tested in each of the last frames, where they were then, by the frame's number as the board counts it
    // after it (one run again, by run-ahead or online, is tested anew)
    struct Tested {
        uint64_t frame = 0;
        std::vector<HitBox> boxes;
    } g_tested[4];
    void NothingTested(const Board &b) {
        Tested &t = g_tested[(b.frame + 1) % std::size(g_tested)];
        t.frame = b.frame + 1;
        t.boxes.clear();
    }
    bool TestAttack(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const uint32_t box = c.a[0];
        if (!IsRom(box)) {
            return false;
        }
        bool players = false;
        for (uint32_t at = box + 0xA, n = 0; n < 8 && RomWord(b, at) >= 0; at += 4, n++) {
            players |= RomWord(b, at) == 0;
        }
        PushAt(b, c.a[6], RomWord(b, box), RomWord(b, box + 2), RomWord(b, box + 4), RomWord(b, box + 6),
               players ? HitBox::Bullet : HitBox::Shot, g_tested[(b.frame + 1) % std::size(g_tested)].boxes);
        return false;
    }
    bool TestPickup(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const uint32_t box = c.a[0];
        if (IsRom(box)) {
            std::vector<HitBox> &into = g_tested[(b.frame + 1) % std::size(g_tested)].boxes;
            const int x = RomWord(b, box), y = RomWord(b, box + 2), w = RomWord(b, box + 4), h = RomWord(b, box + 6);
            const int left = SWord(b, c.a[6] + 0x3C) + x, bottom = SWord(b, c.a[6] + 0x40) + y;
            const HitBox made{static_cast<float>(left), static_cast<float>(0x1F0 - (bottom + h)), static_cast<float>(left + w),
                              static_cast<float>(0x1F0 - bottom), HitBox::Pickup, 2};
            if (made.x1 > 0 && made.x0 < 320 && made.y1 > 0 && made.y0 < 224) {
                into.push_back(made);
            }
        }
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        // (both tables: the one being made this frame and the one tested against; each thing once, at its place now)
        std::vector<uint32_t> seen;
        for (const uint32_t table : kTargetTables) {
            const int count = std::min<int>(Word(b, table + 0x100), 64);
            for (int slot = 0; slot < count; slot++) {
                const uint32_t object = Long(b, table + static_cast<uint32_t>(slot) * 4);
                if (object >> 16 == 0x10 && std::find(seen.begin(), seen.end(), object) == seen.end()) {
                    seen.push_back(object);
                    PushHurt(b, object, out);
                }
            }
        }
        const Tested &t = g_tested[b.frame % std::size(g_tested)];
        if (t.frame == b.frame) {
            out.insert(out.end(), t.boxes.begin(), t.boxes.end());
        }
    }

    bool FirstMission(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = runngun::TargetStage(b);
        if (want >= 0 && want < kMissions && Byte(b, kBiosMode) == 2) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(want);
        }
        return false;
    }

    // ---- Checkpoints: the mission's own script is run on, with the camera as fast as the game ever moves it ----
    // A mission is played in parts (0x10C2FA, from 0: each its own map and script). The script (the object at 0x101414,
    // at its +0x6E: a byte of what to do and one of how long the step is) waits for the camera to have been as far as a
    // place (0, 019FF2), for a time (1, 01A000) or for a group of what it brought in to be gone (2, 01A01E), and does all
    // else at once: brings in enemies, prisoners and scenery (7, 01A10A) and the rest
    constexpr uint32_t kPart = 0x10C2FA, kCameraFurthest = 0x10E99E, kScriptObject = 0x101414;
    constexpr uint32_t kWaitTimePc = 0x01A000, kWaitGroupPc = 0x01A01E, kWaitDonePc = 0x01A046;
    constexpr uint32_t kBringInPc = 0x01A10A;
    // 0C7CB0: how far the camera is to move (16.16) is in D0 and D1
    constexpr uint32_t kMoveCameraPc = 0x0C7CB0;
    // 0C1126: a soldier waits to come in (as a mission begins, or a life is lost)
    constexpr uint32_t kSoldierWaitsPc = 0x0C1126;
    int CurrentPart(const Board &b) {
        return InStage(b) ? Word(b, kPart) : -1;
    }
    // Where each mission's checkpoints and its boss are: its part, and how far the camera has been in it
    struct Place {
        int part, x;
    };
    constexpr int kPlaces = 4;
    constexpr Place kPlace[kMissions][kPlaces] = {
        {{0, 1312}, {0, 2344}, {0, 3216}, {0, 3368}},  // the market, the old town, the gate; the bomber
        {{1, 1008}, {1, 2048}, {2, 2912}, {2, 3872}},  // the quarry, its far end, the tomb; its machine
        {{0, 1544}, {0, 3944}, {0, 5980}, {0, 6488}},  // the train: the first tanks, the town, the last carriages; the end
        {{0, 1256}, {0, 2408}, {0, 4408}, {0, 5520}},  // the market street, the river, the shacks; the boss
        {{0, 1208}, {1, 688}, {2, 1056}, {2, 2560}},   // the street, the lift, the sewer; the boss
        {{0, 2352}, {1, 1568}, {1, 3856}, {2, 0}},     // the snow, the base, its far end; the last
    };
    Place Target(const Board &b, int point) {
        return kPlace[Word(b, kMission)][point];
    }
    bool AtPlace(const Board &b, int point) {
        const int mission = InStage(b) ? Word(b, kMission) : -1;
        if (mission < 0 || mission >= kMissions || point < 0 || point >= kPlaces) {
            return true;
        }
        const Place to = Target(b, point);
        const int part = CurrentPart(b);
        return part > to.part || (part == to.part && Word(b, kCameraFurthest) >= to.x);
    }
    // How far the camera is to have been, in the part being played (beyond it, while the place is in a later one), or -1
    int Going(const Board &b) {
        const int point = runngun::SkippingTo(b), mission = InStage(b) ? Word(b, kMission) : -1;
        if (point < 0 || point >= kPlaces || mission < 0 || mission >= kMissions) {
            return -1;
        }
        const Place to = Target(b, point);
        const int part = CurrentPart(b);
        return part < to.part ? 0x7FFF : to.x;
    }
    // The camera goes the way the map has it go (0x10E9B6: 0 right, 1 left, 2 down, 3 up), how far it has been in that
    // way kept at 0x10E99E; across that way it may go between two bounds from a line the map sets (0x10E9AE / B0 / B2 / B4:
    // the left, top, right and bottom bounds, 0x8000 none; the line, 0x10E9A6 for x and 0x10E9AA for y). The soldiers
    // follow it there in play; run on without them, it goes to the bound the way is open, where they come in
    // The ground's plane, and three more; their blocks are Metal Slug 2's with two bytes more in front of the sprite
    constexpr uint32_t kPlanes[] = {0x10C72E, 0x10D7B6, 0x10E83E, 0x10E8C6};
    constexpr mslug2::Layout kPlaneLayout = {0x2C, 0x2E, 0x32, 0x34, 0x36, 0x38, 0x3E, 0x42, 0x83, 0x84, 0x86};
    constexpr uint32_t kCameraX = 0x10E98E, kCameraY = 0x10E992, kCameraWay = 0x10E9B6, kCameraBounds = 0x10E9AE;
    constexpr uint32_t kCameraLineX = 0x10E9A6, kCameraLineY = 0x10E9AA;
    int Across(const Board &b, uint32_t low, uint32_t high, uint32_t line) {
        const int lo = SWord(b, kCameraBounds + low), hi = SWord(b, kCameraBounds + high);
        const int open = lo != -0x8000 && lo != 0 ? lo : hi != -0x8000 ? hi : 0;
        return SWord(b, line) + open;
    }
    bool MoveCamera(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const int to = Going(b);
        if (to < 0) {
            return false;
        }
        const int by = std::clamp(to - Word(b, kCameraFurthest), 0, 8);
        const auto step = [](int d) { return static_cast<uint32_t>(std::clamp(d, -8, 8)) << 16; };
        switch (Word(b, kCameraWay)) {
        case 1:
            c.d[0] = step(-by);
            c.d[1] = step(Across(b, 2, 6, kCameraLineY) - SWord(b, kCameraY));
            break;
        case 2:
            c.d[0] = step(Across(b, 0, 4, kCameraLineX) - SWord(b, kCameraX));
            c.d[1] = step(by);
            break;
        case 3:
            c.d[0] = step(Across(b, 0, 4, kCameraLineX) - SWord(b, kCameraX));
            c.d[1] = step(-by);
            break;
        default:
            c.d[0] = step(by);
            c.d[1] = step(Across(b, 2, 6, kCameraLineY) - SWord(b, kCameraY));
            break;
        }
        return false;
    }
    bool SoldierWaits(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (!runngun::PointAhead(b) || !InStage(b)) {
            return false;
        }
        Return(c);
        return true;
    }
    // A wait on the way there is over before it begins
    bool Wait(M68K &c) {
        if (Going(static_cast<Board &>(c.bus)) < 0) {
            return false;
        }
        c.pc = kWaitDonePc;
        return true;
    }
    // A part of a mission ends when something there the soldiers reach says so (018F40: 0x10C303 set to 0, the next part),
    // with a soldier about (018704 tests it): on the way to a later part, at its script's end, it ends as if they had
    constexpr uint32_t kPartOverPc = 0x018704, kPartEndsPc = 0x01870C, kPartOver = 0x10C303;
    bool PartOver(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (Going(b) != 0x7FFF || Rom(b, Long(b, kScriptObject + 0x6E)) != 3) {
            return false;
        }
        SetByte(b, kPartOver, 0);
        c.pc = kPartEndsPc;
        return true;
    }
    // The map's own script (from 0x10E964: what the camera may do, piece by piece) waits for the soldiers to be standing
    // in a box (0C84BE); on the way, with them not yet come, it goes on (0C83F8)
    constexpr uint32_t kMapWaitsPc = 0x0C84BE, kMapGoesOnPc = 0x0C83F8;
    // (once a frame: the map's script may go round to the same wait, and would go round for ever)
    constexpr int kMapWentOnWord = 34; // (Board::featureWords: the frame it last went on, + 1)
    bool MapWaits(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t now = static_cast<uint32_t>(b.frame) + 1;
        if (Going(b) < 0 || b.featureWords[kMapWentOnWord] == now) {
            return false;
        }
        b.featureWords[kMapWentOnWord] = now;
        c.pc = kMapGoesOnPc;
        return true;
    }
    // What would be out of sight behind the player by then does not come
    bool BringIn(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const int to = Going(b);
        if (to < 0 || to - Word(b, kCameraFurthest) < 0x140) {
            return false;
        }
        c.a[0] += Rom(b, c.a[0] + 1);
        Return(c);
        return true;
    }

    // ---- A vehicle on call ----
    // The game drops a Slug in from above itself (0657A8: the Slug's first routine 092A32 made, at +0x28 / +0x2C (16.16) x
    // in the world and y upwards, 0x1FF high, to fall to the ground and stand empty, to be jumped into). Called, a soldier
    // standing (0C1FA6, the routine's start) goes there that frame, and the Slug made (0657CE, A0) falls above him. While
    // riding, a player's word at 0x10C608 / 0x10C62C is the vehicle's (its address's low word)
    constexpr uint32_t kStandingPc = 0x0C1FA6, kDropSlugPc = 0x0657A8, kSlugDroppedPc = 0x0657CE;
    constexpr uint32_t kSlugCode = 0x092A32, kSlugCodeEnd = 0x094E78; // (the Slug's routines)
    constexpr int kCalledWord = 32;  // (Board::featureWords: 1 for each side whose call waits)
    constexpr int kDroppingWord = 35; // (and the side, + 1, whose Slug is being made)
    bool SlugAbout(const Board &b) {
        for (uint32_t object = 0x1010A4; object < 0x106000; object += 0xB0) {
            const uint32_t at = Long(b, object);
            if (at >= kSlugCode && at < kSlugCodeEnd) {
                return true;
            }
        }
        return false;
    }
    bool AsksForVehicle(const Board &b, int side) {
        return Playing(b, side) && (Byte(b, side ? 0x10FD9D : 0x10FD97) & 0x80) != 0;
    }
    void CallVehicle(Board &b, int side) {
        if (Word(b, kVehicle[side]) == 0 && !SlugAbout(b)) {
            b.featureWords[kCalledWord + side] = 1;
        }
    }
    bool Standing(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int side = c.a[6] == kSoldier[1] ? 1 : c.a[6] == kSoldier[0] ? 0 : -1;
        if (side < 0 || !b.featureWords[kCalledWord + side]) {
            return false;
        }
        b.featureWords[kCalledWord + side] = 0;
        if (Word(b, kVehicle[side]) != 0 || !InStage(b) || SlugAbout(b)) {
            return false;
        }
        b.featureWords[kDroppingWord] = static_cast<uint32_t>(side + 1);
        c.pc = kDropSlugPc;
        return true;
    }
    bool SlugDropped(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int side = static_cast<int>(b.featureWords[kDroppingWord]) - 1;
        b.featureWords[kDroppingWord] = 0;
        if (side < 0 || side > 1) {
            return false;
        }
        const uint32_t slug = c.a[0], soldier = kSoldier[side];
        const auto setLong = [&b](uint32_t at, uint32_t v) {
            SetWord(b, at, static_cast<uint16_t>(v >> 16));
            SetWord(b, at + 2, static_cast<uint16_t>(v));
        };
        setLong(slug + 0x28, Long(b, soldier + 0x28));
        // Made by the soldier, the Slug is linked to run after him (0040BC: after A6, +4 the one before, +8 the one after,
        // +0xC the maker, +0x10 the depth); but a soldier takes a Slug only in the frame it offers itself (0AA488), so it
        // goes before both soldiers instead, made by the mission's script
        uint32_t first = soldier;
        while (Long(b, first + 4) == kSoldier[0] || Long(b, first + 4) == kSoldier[1]) {
            first = Long(b, first + 4);
        }
        const uint32_t before = Long(b, slug + 4), after = Long(b, slug + 8), last = Long(b, first + 4);
        setLong(before + 8, after);
        setLong(after + 4, before);
        setLong(slug + 4, last);
        setLong(slug + 8, first);
        setLong(last + 8, slug);
        setLong(first + 4, slug);
        setLong(slug + 0xC, kScriptObject);
        SetWord(b, slug + 0x10, static_cast<uint16_t>(Word(b, kScriptObject + 0x10) + 1));
        return false;
    }

    // ---- Loadout ----
    // As 0C0928 gives a weapon picked up, without its sound
    void GiveWeapon(Board &b, int side, int weapon) {
        const uint32_t soldier = kSoldier[side];
        if (Byte(b, soldier + 0x93) == 3) { // (a mummy holds none)
            return;
        }
        SetByte(b, soldier + 0x95, 0);
        SetByte(b, soldier + 0x94, 1);
        SetByte(b, kArms + 6 + static_cast<uint32_t>(side), static_cast<uint8_t>(weapon));
        SetByte(b, kArms + 4 + static_cast<uint32_t>(side), Rom(b, kWeaponKind + static_cast<uint32_t>(weapon)));
        SetByte(b, kArms + 2 + static_cast<uint32_t>(side), 0);
        SetWord(b, kArms + 0xC + static_cast<uint32_t>(side) * 2,
                static_cast<uint16_t>(RomWord(b, kWeaponShots + static_cast<uint32_t>(weapon) * 2)));
    }
    bool NewLife(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int pick = runngun::StartWeapon(b);
        if (pick >= 0 && pick < static_cast<int>(std::size(kWeaponNumbers)) && Byte(b, kBiosMode) == 2 &&
            (c.a[6] == kSoldier[0] || c.a[6] == kSoldier[1])) {
            GiveWeapon(b, c.a[6] == kSoldier[1] ? 1 : 0, kWeaponNumbers[pick]);
        }
        return false;
    }
    void InfiniteAmmo(Board &b) {
        for (int side = 0; side < 2; side++) {
            const int weapon = Byte(b, kArms + 6 + static_cast<uint32_t>(side));
            const uint32_t shots = kArms + 0xC + static_cast<uint32_t>(side) * 2;
            if (InStage(b) && Playing(b, side) && weapon > 0 && weapon < 16) {
                const int full = RomWord(b, kWeaponShots + static_cast<uint32_t>(weapon) * 2);
                if (full > 0 && SWord(b, shots) < full) {
                    SetWord(b, shots, static_cast<uint16_t>(full));
                }
            }
        }
    }

    // Invincibility: the game's own switch for it (a bit its developers' settings kept), which every soldier and vehicle
    // reads before it can be hurt
    constexpr uint32_t kDebugSwitches = 0x10F000;
    void Invincible(Board &b, bool on) {
        const uint8_t now = Byte(b, kDebugSwitches);
        if (!InGame(b)) { // (the BIOS's memory test fills it in its turn)
            return;
        }
        if (on && !(now & 0x80)) {
            SetByte(b, kDebugSwitches, now | 0x80);
        } else if (!on && (now & 0x80)) {
            SetByte(b, kDebugSwitches, now & 0x7F);
        }
    }

    // A vehicle's armour is its rider's word at +0x18 (0AAA42: 0x10 off it a hit)
    void InfiniteArmour(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t armour = kVehicle[side] + 0x18;
            if (InStage(b) && Word(b, kVehicle[side]) != 0 && SWord(b, armour) > 0 && SWord(b, armour) < kFullArmour) {
                SetWord(b, armour, kFullArmour);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (int side = 0; side < 2; side++) {
            if (InStage(b) && Playing(b, side) && Byte(b, kStatus[side] + 0x84) < kFullLives) {
                SetByte(b, kStatus[side] + 0x84, kFullLives);
            }
        }
    }
    void InfiniteGrenades(Board &b) {
        if (!InStage(b)) {
            return;
        }
        for (int side = 0; side < 2; side++) {
            if (Playing(b, side) && Byte(b, kArms + 8 + static_cast<uint32_t>(side)) < kFullGrenades) {
                SetByte(b, kArms + 8 + static_cast<uint32_t>(side), kFullGrenades);
            }
            const uint32_t shells = kVehicle[side] + 0x1F;
            if (Word(b, kVehicle[side]) != 0 && Byte(b, shells) < kFullShells) {
                SetByte(b, shells, kFullShells);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (InStage(b) && Byte(b, kClock) > 0 && Byte(b, kClock) < kFullClock) {
            SetByte(b, kClock, kFullClock);
        }
    }

    // From power-on to a mission's beginning, or (stage -1, Score attack) to player 1's game begun: a coin and Start at
    // the title, then A through the soldier select
    int UnseenTo(Board &b, int stage, bool /*toBoss*/) {
        if (b.frame >= 4000 || (stage < 0 ? b.frame >= 1100 && InGame(b) : InStage(b))) {
            return -1;
        }
        if (b.frame < 1100) {
            return 0;
        }
        const uint64_t t = (b.frame - 1100) % 60;
        if (!InGame(b)) {
            return t < 4 && (b.dips & 0x40u) && (stage >= 0 || b.frame < 1160) ? kUnseenCoin : t >= 30 && t < 34 ? kUnseenStart : 0;
        }
        return t % 30 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    uint32_t Score(const Board &b) {
        return InGame(b) ? runngun::FromBcd(Long(b, kScore1)) : 0;
    }

    runngun::Facts Facts() {
        runngun::Facts f;
        f.stages = {"Mission 1", "Mission 2", "Mission 3", "Mission 4", "Mission 5", "Final Mission"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kFirstMissionPc, "first mission", FirstMission);
                AddHook(kNewLifePc, "new life", NewLife);
                AddHook(kTestAttackPc, "attack tested", TestAttack);
                AddHook(kTestPickupPc, "item tested", TestPickup);
                AddHook(kMoveCameraPc, "camera moves", MoveCamera);
                AddHook(kSoldierWaitsPc, "soldier waits", SoldierWaits);
                AddHook(kWaitTimePc, "script waits a time", Wait);
                AddHook(kWaitGroupPc, "script waits for a group", Wait);
                AddHook(kBringInPc, "brought in", BringIn);
                AddHook(kPartOverPc, "part over", PartOver);
                AddHook(kMapWaitsPc, "map waits", MapWaits);
                AddHook(kStandingPc, "standing", Standing);
                AddHook(kSlugDroppedPc, "slug dropped", SlugDropped);
            }
        };
        f.stage = CurrentStage;
        f.scenery = [](Board &b) {
            if (!mslug2::FillsPicture(b, kPlanes[0], kPlaneLayout)) {
                return false;
            }
            b.video.beforeScene = [](void *board) { mslug2::PlaceColumns(*static_cast<Board *>(board), kPlanes, kPlaneLayout); };
            b.video.beforeSceneOf = &b;
            return true;
        };
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.weapons = {"Shotgun", "Rocket Launcher", "Flame Shot", "Heavy Machine Gun", "Laser Gun", "Enemy Chaser", "Iron Lizard",
                     "Drop Shot", "Super Grenade"};
        f.infiniteAmmo = InfiniteAmmo;
        f.invincible = Invincible;
        f.infiniteHealth = InfiniteArmour;
        f.infiniteLives = InfiniteLives;
        f.infiniteBombs = InfiniteGrenades;
        f.infiniteTime = InfiniteTime;
        f.points = {"Checkpoint 1", "Checkpoint 2", "Checkpoint 3", "Boss"};
        f.atPoint = AtPlace;
        f.vehicle = "Slug";
        f.vehicleButton = "D";
        f.asks = AsksForVehicle;
        f.callVehicle = CallVehicle;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Pickup);
        f.score = Score;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        const auto say = [&g](const char *name, const char *title, const char *description) {
            for (recomp::FeatureInfo &info : g.features) {
                if (info.name == name) {
                    info.title = title;
                    info.description = description;
                }
            }
        };
        say("infinite_health", "Infinite vehicle armour", "No vehicle breaks down: its armour is full again after every hit.");
        say("infinite_bombs", "Infinite grenades", "Grenades, and a vehicle's cannon shells, are refilled as they are used.");
        say("hit_box_ship", "Player", "Where a soldier, and a vehicle, can be hit.");
        say("hit_box_bullet", "Enemy attacks", "Enemy fire, blasts and blades, on the frames they can hit.");
        say("hit_box_body", "Enemies", "Enemies and whatever else your shots can hit.");
        say("hit_box_shot", "Player attacks", "Your shots, grenades, blasts and knife, as the game tests them.");
        say("hit_box_pickup", "Pickups", "Where an item is taken: it meets the soldier's box.");
        static const auto before = g.beforeFrame;
        g.beforeFrame = [](Board &b, const std::vector<int> &values) {
            NothingTested(b);
            before(b, values);
        };
        // (its sound program plays music for commands 20 to 30: 0x31 is its limit, at 2279 in its M1)
        g.soundtrack = {Soundtrack::Driver::Nazca, 0x0084, 0, 0, 0x31, 0x06, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
