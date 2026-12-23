// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Metal Slug 4: its addresses (all of them here, none in the toolkit), filled into runngun::Facts (runtime/runngun.h).
// The engine is Metal Slug 3's (games/mslug3), moved about in the program and its work RAM: the same objects (0xB0
// bytes each), a5 at 108000, missions played in parts. Each address was found from the game's own code and RAM as it runs.
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "../../mslug2/src/planes.h"
#include "songs.h"

#include <algorithm>
#include <iterator>

namespace neogecomp {

namespace {
    // The planes' blocks (../../mslug2/src/planes.h), a mission's ground first
    constexpr uint32_t kPlanes[] = {0x10CAD4, 0x10AA54, 0x10EB54, 0x10EBD4};
    // Where a plane's map is: its number's bank (from 0002CE, with what is added) and 16 bits more
    constexpr mslug2::Layout kPlaneLayout = [] {
        mslug2::Layout l = mslug2::kLater;
        l.map = [](const Board &b, uint32_t about) {
            const uint32_t bank = 0x2CE + static_cast<uint32_t>(mslug2::RomWord(b, about)) * 8;
            const uint32_t at = mslug2::RomLong(b, bank + 2) + static_cast<uint32_t>(mslug2::RomWord(b, about + 2));
            return at < 0x200000 ? at : ((mslug2::RomWord(b, bank) & 7) + 1) * 0x100000u + (at & 0xFFFFF);
        };
        return l;
    }();

    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    // The mission (a byte, 0-5: Missions 1 to 5 and the Final Mission; 0BA30A sets it from D0), the clock (BCD) and player
    // 1's score (BCD)
    constexpr uint32_t kMission = 0x10ED5E, kClock = 0x10ED5C, kScore1 = 0x1066D6;
    // The mission's object (0B9E42 its routine while the mission is played: the clock runs there)
    constexpr uint32_t kMissionObject = 0x100B5C, kPlaying = 0x0B9E42;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayer1 = 0x10FDB6, kBiosPlayer2 = 0x10FDB7;
    // Each player's state (lives at +0x7F), soldier (+0x80 its arms, below) and arms (+4 the weapon, +5 the one before
    // it, +7 grenades, +0xC shots, FFFF the pistol's; 0C4600 gives a new life the pistol and ten grenades)
    constexpr uint32_t kStatus[2] = {0x100A0A, 0x100ABA}, kSoldier[2] = {0x100CBC, 0x100D6C}, kArms[2] = {0x10EDE6, 0x10EDF6};
    constexpr uint32_t kWeapon = 4, kWeaponBefore = 5, kGrenades = 7, kShots = 0xC;
    // Each player's vehicle (0x10ED88, 0x10EDB4): +0 its address's low word while riding, +0x1C (u16) armour, +0x25 (u8)
    // shells (0C070E sets them as a soldier gets in)
    constexpr uint32_t kVehicle[2] = {0x10ED88, 0x10EDB4};
    constexpr int kMissions = 6, kFullClock = 0x60, kFullGrenades = 10, kFullLives = 2, kFullShells = 10;

    // 0B9772: a new game's first mission is about to be set from D0 (moveq #0 before it)
    constexpr uint32_t kFirstMissionPc = 0x0B9772;
    // 0C464A: a soldier coming in has been given what a life begins with (A4 his arms, A0 the soldier)
    constexpr uint32_t kNewLifePc = 0x0C464A;
    // The weapons, 10 bytes each by number (0C4C7C, as 0C4DCA gives one picked up): +1 its kind, +2 a byte the arms keep,
    // +4 the shots it comes with
    constexpr uint32_t kWeaponTable = 0x0C4C7C;
    // The weapons a player may begin with, by the game's numbers (Facts::weapons in the same order: 2-6 Metal Slug 2's
    // five, 12-15 Metal Slug X's four, 17 Metal Slug 3's Thunder Cloud, 18 this game's Dual Machine Gun (seen fired: two
    // streams of bullets); 7-11 the first five again, 0 and 1 the pistols; 16 a pod above the soldier that fires bolts,
    // not offered, its name not known here)
    constexpr int kWeaponNumbers[] = {2, 3, 4, 5, 6, 12, 13, 14, 15, 17, 18};
    constexpr int kLastWeapon = 18;
    // 0C8750: a soldier touched by an attack is hurt unless the developers' switch (10F000 bit 7) says not (0C876E)
    constexpr uint32_t kHurtPc = 0x0C8750, kNotHurtPc = 0x0C876E;
    // 0910CA: the same for a soldier hurt another way, not hurt at 0910F2
    constexpr uint32_t kHurtOtherPc = 0x0910CA, kNotHurtOtherPc = 0x0910F2;

    bool Playing(const Board &b, int side) {
        return Byte(b, side ? kBiosPlayer2 : kBiosPlayer1) == 1;
    }
    bool InGame(const Board &b) {
        const uint8_t one = Byte(b, kBiosPlayer1), two = Byte(b, kBiosPlayer2);
        return b.l.cartVectors && b.frame >= 1000 && Byte(b, kBiosMode) == 2 && (one == 1 || one == 2 || two == 1 || two == 2);
    }
    bool InStage(const Board &b) {
        return InGame(b) && Byte(b, kMission) < kMissions && Long(b, kMissionObject) == kPlaying;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Byte(b, kMission) : -1;
    }

    // The bank at 200000 as the game had it when it last tested an attack: the records of what can be hit are read with
    // it after the frame, when the bank may be another (the soldiers' are in the banked part of the program)
    size_t g_testBank = 0;
    bool g_testBankSeen = false;
    // A byte of the cartridge as the 68000 sees it then (the banks at 200000)
    uint8_t Rom(const Board &b, uint32_t address) {
        const size_t bank = g_testBankSeen ? g_testBank : b.l.bankBase;
        const size_t at = address >= 0x200000 && address < 0x300000 ? bank + (address & 0xFFFFF) : address;
        return address < 0x100000 || (address >= 0x200000 && address < 0x300000) ? (at < b.program.size() ? b.program[at] : 0xFF) : 0xFF;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }

    bool IsRom(uint32_t address) {
        return (address >= 0x400 && address < 0x100000) || (address >= 0x200000 && address < 0x300000);
    }

    // ---- Hit boxes ----
    // The collision test (007F02, an attacker A6 testing a record of its own, A0): +3 the kinds it can hit (bit 0 the
    // players), from +0x12 its boxes, x, y, width and height from where the attacker is (+0x3C, +0x40: x, and y upwards
    // from 0x1F0 its top), turned by +0x15's bits 0 and 1, a word of 0x8000 the end. What can be hit is in one of two
    // lists (0x105E86, 0x106058; the byte at 0x105E84 says which is being tested against): from +0xD0 a long each, up to
    // 64. A thing's own record is at its +0x50, its boxes from +0x12 the same way, from where it was (+0x44, +0x48)
    constexpr uint32_t kTestAttackPc = 0x007F02;
    constexpr uint32_t kTargetLists[2] = {0x105E86, 0x106058};
    // An item is taken when its box (from a table by its +0x84: x, y, width and height from where it is, +0x44 and +0x48,
    // turned by +0x15) meets a soldier's, each soldier in turn. The box is looked up just before 038350 (A0 after it); one
    // picture of it a frame is enough
    constexpr uint32_t kTestPickupPc = 0x038350;

    void PushAt(const Board &b, uint32_t object, int ox, int oy, int x, int y, int w, int h, HitBox::Kind kind,
                std::vector<HitBox> &out) {
        const uint8_t turned = Byte(b, object + 0x15);
        if (turned & 1) {
            x = -(x + w);
        }
        if (turned & 2) {
            y = -(y + h);
        }
        const int left = ox + x, bottom = oy + y;
        const HitBox made{static_cast<float>(left), static_cast<float>(0x1F0 - (bottom + h)), static_cast<float>(left + w),
                          static_cast<float>(0x1F0 - bottom), kind, 2};
        if (made.x1 > 0 && made.x0 < 320 && made.y1 > 0 && made.y0 < 224 && made.x1 > made.x0 && made.y1 > made.y0) {
            out.push_back(made);
        }
    }
    void PushList(const Board &b, uint32_t object, uint32_t record, int ox, int oy, HitBox::Kind kind, std::vector<HitBox> &out) {
        for (uint32_t at = record + 0x12, n = 0; n < 16 && RomWord(b, at) != -0x8000; at += 8, n++) {
            PushAt(b, object, ox, oy, RomWord(b, at), RomWord(b, at + 2), RomWord(b, at + 4), RomWord(b, at + 6), kind, out);
        }
    }
    bool IsPlayers(const Board &b, uint32_t object);
    void PushHurt(const Board &b, uint32_t object, std::vector<HitBox> &out) {
        const uint32_t record = Long(b, object + 0x50);
        if (IsRom(record)) {
            PushList(b, object, record, SWord(b, object + 0x44), SWord(b, object + 0x48),
                     IsPlayers(b, object) ? HitBox::Ship : HitBox::Body, out);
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
        g_testBank = b.l.bankBase;
        g_testBankSeen = true;
        const uint32_t record = c.a[0];
        if (!IsRom(record)) {
            return false;
        }
        PushList(b, c.a[6], record, SWord(b, c.a[6] + 0x3C), SWord(b, c.a[6] + 0x40),
                 (Rom(b, record + 3) & 1) ? HitBox::Bullet : HitBox::Shot, g_tested[(b.frame + 1) % std::size(g_tested)].boxes);
        return false;
    }
    uint32_t g_lastPickup = 0;
    uint64_t g_lastPickupFrame = 0;
    bool TestPickup(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (!IsRom(c.a[0]) || (g_lastPickup == c.a[6] && g_lastPickupFrame == b.frame)) {
            return false;
        }
        g_lastPickup = c.a[6];
        g_lastPickupFrame = b.frame;
        const uint32_t box = c.a[0];
        PushAt(b, c.a[6], SWord(b, c.a[6] + 0x44), SWord(b, c.a[6] + 0x48), RomWord(b, box), RomWord(b, box + 2),
               RomWord(b, box + 4), RomWord(b, box + 6), HitBox::Pickup, g_tested[(b.frame + 1) % std::size(g_tested)].boxes);
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        // (both lists: the one being made this frame and the one tested against; each thing once, at its place now)
        std::vector<uint32_t> seen;
        for (const uint32_t list : kTargetLists) {
            for (uint32_t slot = 0; slot < 64; slot++) {
                const uint32_t object = Long(b, list + 0xD0 + slot * 4);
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
        // (items test every other frame: the last frame's stay up for this one, or they would flicker)
        const Tested &last = g_tested[(b.frame + std::size(g_tested) - 1) % std::size(g_tested)];
        if (last.frame + 1 == b.frame) {
            for (const HitBox &h : last.boxes) {
                if (h.kind == HitBox::Pickup) {
                    out.push_back(h);
                }
            }
        }
    }
    bool IsPlayers(const Board &b, uint32_t object) {
        // (a soldier, or the vehicle one rides, is the player's: its address's low word kept for the rider)
        const uint16_t low = static_cast<uint16_t>(object);
        return object == kSoldier[0] || object == kSoldier[1] || (low && (Word(b, kVehicle[0]) == low || Word(b, kVehicle[1]) == low));
    }

    // ---- Checkpoints: the parts of a mission ----
    // A mission is played in parts (0B96CA: each mission's list, 0B972C the part's record: its map, script, music and how
    // far along the map's path it begins), some of them other ways to the same place, or the same map entered further on.
    // The part played is at the mission's +0x71; when something in it says which comes next (0BA320, 0x10ED5F) and the
    // soldiers are free, the part ends and the next is set up from its record (0B99EC), as the mission's first is. A
    // checkpoint is a part, set up as the game sets it up when it is reached
    constexpr uint32_t kPartPc = 0x0B99EC, kNextPart = 0x10ED5F, kPart = kMissionObject + 0x71;
    // (the parts the developers named for the boss, ボ, are each mission's last place; Mission 2 has one part between its
    // beginning and its boss, so both its checkpoints are that part)
    constexpr int kPlaces = 3;
    constexpr uint8_t kPlacePart[kMissions][kPlaces] = {
        {1, 2, 3},   // the road with the bikers, the canal; the boss
        {1, 1, 2},   // the ruins; the tower
        {1, 5, 3},   // the valley of the helicopters, the snowfield of the tanks; the boss
        {2, 4, 6},   // the tomb's halls, the town; the boss
        {2, 3, 5},   // below the deck, the deck; the boss (on the battleship)
        {4, 8, 10},  // the factory's halls further in, and further still; the boss
    };
    bool AtPlace(const Board &b, int point) {
        const int mission = CurrentStage(b);
        if (mission < 0 || point < 0 || point >= kPlaces) {
            return true;
        }
        return Byte(b, kPart) == kPlacePart[mission][point];
    }
    // A mission's first part (the next is part 0 as it begins): the place chosen instead
    bool PartSetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int point = runngun::ChosenPoint(b), mission = Byte(b, kMission);
        if (point >= 0 && point < kPlaces && mission < kMissions && Byte(b, kNextPart) == 0 && Byte(b, kBiosMode) == 2) {
            SetByte(b, kNextPart, kPlacePart[mission][point]);
        }
        return false;
    }

    bool FirstMission(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = runngun::TargetStage(b);
        if (want >= 0 && want < kMissions && Byte(b, kBiosMode) == 2) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(want);
        }
        return false;
    }
    // ---- A vehicle on call ----
    // The game drops a Slug in from above itself (0AF964: the Slug's first routine 07DA92 made, at +0x28 / +0x2C (16.16) x
    // in the world and y upwards, 0x1FF high, to fall to the ground and stand empty, to be jumped into). Called, a soldier
    // standing (0C75FE, the routine's start) goes there that frame, and the Slug made (A0 at the end, 0AF98A) falls above him
    constexpr uint32_t kStandingPc = 0x0C75FE, kDropSlugPc = 0x0AF964, kSlugDroppedPc = 0x0AF98A;
    constexpr uint32_t kSlugCode = 0x07D600, kSlugCodeEnd = 0x07E400; // (the Slug's routines)
    constexpr uint32_t kScriptObject = 0x100C0C; // (the mission's script: 084416)
    constexpr int kCalledWord = 32;   // (Board::featureWords: 1 for each side whose call waits)
    constexpr int kDroppingWord = 35; // (and the side, + 1, whose Slug is being made)
    constexpr int kFullArmourWord = 36; // (and 37: the most each side's vehicle armour has held this ride)
    bool SlugAbout(const Board &b) {
        for (uint32_t object = kSoldier[0]; object < 0x105E00; object += 0xB0) {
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
        // Made by the soldier, the Slug is linked to run after him (002174: after A6, +4 the one before, +8 the one after,
        // +0xC the maker, +0x10 the depth); but a soldier takes a Slug only in the frame it offers itself, so it goes
        // before both soldiers instead, made by the mission's script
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
    // A vehicle's armour is its rider's word at +0x1C, full as it is got into (its own +0x4E, 0x28 for the Slug called;
    // other vehicles have their own): kept at the most it has held this ride
    void InfiniteArmour(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t armour = kVehicle[side] + 0x1C;
            uint32_t &full = b.featureWords[kFullArmourWord + side];
            if (!InStage(b) || Word(b, kVehicle[side]) == 0) {
                full = 0;
                continue;
            }
            const int now = SWord(b, armour);
            if (now > static_cast<int>(full)) {
                full = static_cast<uint32_t>(now);
            } else if (now > 0 && now < static_cast<int>(full)) {
                SetWord(b, armour, static_cast<uint16_t>(full));
            }
        }
    }

    // ---- Loadout ----
    // As 0C4DCA gives a weapon picked up, without its sound
    void GiveWeapon(Board &b, int side, int weapon) {
        const uint32_t arms = kArms[side], entry = kWeaponTable + static_cast<uint32_t>(weapon) * 10;
        SetByte(b, arms + kWeaponBefore, Byte(b, arms + kWeapon));
        SetByte(b, arms + kWeapon, static_cast<uint8_t>(weapon));
        SetByte(b, arms + 3, Rom(b, entry + 2));
        SetByte(b, arms + 2, 0);
        SetWord(b, arms + kShots, static_cast<uint16_t>(RomWord(b, entry + 4)));
        SetByte(b, kSoldier[side] + 0x94, 0);
    }
    bool NewLife(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int pick = runngun::StartWeapon(b);
        const int side = c.a[0] == kSoldier[1] ? 1 : c.a[0] == kSoldier[0] ? 0 : -1;
        if (pick >= 0 && pick < static_cast<int>(std::size(kWeaponNumbers)) && Byte(b, kBiosMode) == 2 && side >= 0) {
            GiveWeapon(b, side, kWeaponNumbers[pick]);
        }
        return false;
    }
    void InfiniteAmmo(Board &b) {
        if (!InStage(b)) {
            return;
        }
        for (int side = 0; side < 2; side++) {
            const int weapon = Byte(b, kArms[side] + kWeapon);
            const uint32_t shots = kArms[side] + kShots;
            if (!Playing(b, side) || weapon < 2 || weapon > kLastWeapon || Word(b, shots) == 0xFFFF) {
                continue;
            }
            const int full = RomWord(b, kWeaponTable + static_cast<uint32_t>(weapon) * 10 + 4);
            if (full > 0 && SWord(b, shots) < full) {
                SetWord(b, shots, static_cast<uint16_t>(full));
            }
        }
    }

    // ---- Cheats ----
    bool Hurt(M68K &c) {
        if (!runngun::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        c.pc = kNotHurtPc;
        return true;
    }
    bool HurtOther(M68K &c) {
        if (!runngun::Protected(static_cast<Board &>(c.bus)) || (c.a[6] != kSoldier[0] && c.a[6] != kSoldier[1])) {
            return false;
        }
        c.pc = kNotHurtOtherPc;
        return true;
    }
    void Invincible(Board &, bool) {
        // (the hook at kHurtPc reads runngun::Protected each time: nothing kept in RAM)
    }
    void InfiniteLives(Board &b) {
        for (int side = 0; side < 2; side++) {
            if (InStage(b) && Playing(b, side) && Byte(b, kStatus[side] + 0x7F) < kFullLives) {
                SetByte(b, kStatus[side] + 0x7F, kFullLives);
            }
        }
    }
    void InfiniteGrenades(Board &b) {
        if (!InStage(b)) {
            return;
        }
        for (int side = 0; side < 2; side++) {
            if (Playing(b, side) && Byte(b, kArms[side] + kGrenades) < kFullGrenades) {
                SetByte(b, kArms[side] + kGrenades, kFullGrenades);
            }
            const uint32_t shells = kVehicle[side] + 0x25;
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
    // (from the title, 1850 on: a coin taken during the opening does not end it; a game begins with the How to play, which
    // A passes)
    constexpr uint64_t kUnseenFrom = 1850;
    int UnseenTo(Board &b, int stage, bool /*toBoss*/) {
        if (b.frame >= 5000 || (stage < 0 ? b.frame >= kUnseenFrom && InGame(b) : InStage(b))) {
            return -1;
        }
        if (b.frame < kUnseenFrom) {
            return 0;
        }
        const uint64_t t = (b.frame - kUnseenFrom) % 60;
        if (!InGame(b)) {
            return t < 4 && (b.dips & 0x40u) && (stage >= 0 || b.frame < kUnseenFrom + 60) ? kUnseenCoin : t >= 30 && t < 34 ? kUnseenStart : 0;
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
                AddHook(kPartPc, "part set up", PartSetUp);
                AddHook(kStandingPc, "soldier standing", Standing);
                AddHook(kSlugDroppedPc, "slug dropped", SlugDropped);
                AddHook(kHurtPc, "soldier hurt", Hurt);
                AddHook(kHurtOtherPc, "soldier hurt another way", HurtOther);
                AddHook(kTestAttackPc, "attack tested", TestAttack);
                AddHook(kTestPickupPc, "item tested", TestPickup);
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
        f.points = {"Checkpoint 1", "Checkpoint 2", "Boss"};
        f.atPoint = AtPlace;
        f.unseenTo = UnseenTo;
        f.weapons = {"Shotgun", "Rocket Launcher", "Flame Shot", "Heavy Machine Gun", "Laser Gun", "Enemy Chaser",
                     "Iron Lizard", "Drop Shot", "Super Grenade", "Thunder Cloud", "Dual Machine Gun"};
        f.infiniteAmmo = InfiniteAmmo;
        f.infiniteHealth = InfiniteArmour;
        f.vehicle = "Slug";
        f.vehicleButton = "D";
        f.asks = AsksForVehicle;
        f.callVehicle = CallVehicle;
        f.invincible = Invincible;
        f.infiniteLives = InfiniteLives;
        f.infiniteBombs = InfiniteGrenades;
        f.infiniteTime = InfiniteTime;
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
        // (its sound program is SNK's own of these years, as Matrimelee's: 20 songs, commands 20 to 33)
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x3038, 0x20, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x15 | 1u << 0x16 | 1u << 0x17 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D | 1u << 0x1E;
        g.soundtrack.twoParamCmds = 1u << 0x14; // (a bank's command and its voice, both)
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
