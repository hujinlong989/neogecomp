// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Metal Slug 3: its addresses (all of them here, none in the toolkit), filled into runngun::Facts (runtime/runngun.h).
// The engine is Metal Slug X's (games/mslugx) with its work RAM laid out anew: the same objects (0xB0 bytes each), a5 at
// 108000, the same developers' switches at 10F000. Each address was found from the game's own code and RAM as it runs.
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "../../mslug2/src/planes.h"
#include "songs.h"

#include <algorithm>
#include <iterator>

namespace neogecomp {

namespace {
    // The planes' blocks (../../mslug2/src/planes.h), a mission's ground first
    constexpr uint32_t kPlanes[] = {0x10C120, 0x10A0A0, 0x10E1A0, 0x10E220};
    // Where a plane's map is: its number's bank (from 001002, with what is added) and 16 bits more
    constexpr mslug2::Layout kPlaneLayout = [] {
        mslug2::Layout l = mslug2::kLater;
        l.map = [](const Board &b, uint32_t about) {
            const uint32_t bank = 0x1002 + static_cast<uint32_t>(mslug2::RomWord(b, about)) * 8;
            const uint32_t at = mslug2::RomLong(b, bank + 2) + static_cast<uint32_t>(mslug2::RomWord(b, about + 2));
            return at < 0x200000 ? at : b.SmaBank(static_cast<uint16_t>(mslug2::RomWord(b, bank))) + (at & 0xFFFFF);
        };
        return l;
    }();

    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    // The mission (a byte, 0-4: Missions 1 to 4 and the Final Mission; 0ED9F4 sets it from D0) and the clock (BCD)
    constexpr uint32_t kMission = 0x10ED7A, kClock = 0x10ED78, kScore1 = 0x10ED18;
    // The mission's object (0ED56C its routine while the mission is played: the clock runs there; 0ED452 the banner)
    constexpr uint32_t kMissionObject = 0x10039C, kPlaying = 0x0ED56C;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayer1 = 0x10FDB6, kBiosPlayer2 = 0x10FDB7;
    // Each player's state (lives at +0x7F), soldier (+0x80 its arms, below) and arms (+3 the weapon, +5 grenades, +0xA
    // shots, FFFF the pistol's; 0216E6 gives a new life the pistol and ten grenades)
    constexpr uint32_t kStatus[2] = {0x10023C, 0x1002EC}, kSoldier[2] = {0x1004FC, 0x1005AC}, kArms[2] = {0x10EAF0, 0x10EAFE};
    // Each player's vehicle (0x10EC14, 0x10EC40): +0 its address's low word while riding, +0x1C (u16) armour, +0x25 (u8)
    // shells (054E2E sets them as a soldier gets in)
    constexpr uint32_t kVehicle[2] = {0x10EC14, 0x10EC40};
    constexpr int kMissions = 5, kFullClock = 0x60, kFullGrenades = 10, kFullLives = 2, kFullArmour = 0x30, kFullShells = 10;

    // 0ECEBE: a new game's first mission is about to be set from D0 (moveq #0 before it)
    constexpr uint32_t kFirstMissionPc = 0x0ECEBE;
    // 021728: a soldier coming in has been given what a life begins with (A4 his arms, A0 the soldier)
    constexpr uint32_t kNewLifePc = 0x021728;
    // The weapons, 10 bytes each by number (021C2E, as 021D68 gives one picked up): +1 its kind, +2 a byte the arms keep,
    // +4 the shots it comes with
    constexpr uint32_t kWeaponTable = 0x021C2E;
    // The weapons a player may begin with, by the game's numbers (Facts::weapons in the same order: 2-6 Metal Slug 2's
    // five, 12-15 Metal Slug X's four, 16 this game's Thunder Cloud (seen fired: a cloud above that strikes ahead); 7-11 the
    // first five again, 0 and 1 the pistols; 17 a dark cloud that strikes the soldier himself, not offered)
    constexpr int kWeaponNumbers[] = {2, 3, 4, 5, 6, 12, 13, 14, 15, 16};
    // 026040: a soldier touched by an attack is hurt unless the developers' switch (10F000 bit 7) says not (02605E)
    constexpr uint32_t kHurtPc = 0x026040, kNotHurtPc = 0x02605E;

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

    // A byte of the cartridge as the 68000 sees it now (the banks at 200000)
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
    // The collision test (01A9E8, an attacker A6 testing a record of its own, A0): +3 the kinds it can hit (bit 0 the
    // players), from +0x12 its boxes, x, y, width and height from where the attacker is (+0x3C, +0x40: x, and y upwards
    // from 0x1F0 its top), turned by +0x15's bits 0 and 1, a word of 0x8000 the end. What can be hit is in one of two
    // lists (0x10E398, 0x10E56A; the byte at 0x10E396 says which is being tested against): from +0xD0 a long each, up to
    // 64. A thing's own record is at its +0x50, its boxes from +0x12 the same way, from where it was (+0x44, +0x48: 01A90A)
    constexpr uint32_t kTestAttackPc = 0x01A9E8;
    constexpr uint32_t kTargetLists[2] = {0x10E398, 0x10E56A};
    // An item is taken when its box (from the table at 06C3F8 by its +0x84: x, y, width and height from where it is, +0x44
    // and +0x48, turned by +0x15) meets a soldier's (kept at 0x10EC6E and 0x10EC76, 0x8000 none): 06C088, each soldier
    // in turn. The box is looked up at 06BBC2 (A0 after it); one picture of it a frame is enough
    constexpr uint32_t kTestPickupPc = 0x06BBC6;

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
    // A mission is played in parts (0ECE1A: each mission's list, 0ECE78 the part's record: its map, script, music and how
    // far along the map's path it begins), some of them other ways to the same place, or the same map entered further on.
    // The part played is at the mission's +0x71; when something in it says which comes next (0EDA0A, 0x10ED7B) and the
    // soldiers are free, the part ends and the next is set up from its record (0ED116), as the mission's first is. A
    // checkpoint is a part, set up as the game sets it up when it is reached
    constexpr uint32_t kPartPc = 0x0ED116, kNextPart = 0x10ED7B, kPart = kMissionObject + 0x71;
    constexpr int kPlaces = 4;
    constexpr uint8_t kPlacePart[kMissions][kPlaces] = {
        {5, 1, 3, 2},   // the beach further on, under the sea, the cave; the sunset
        {2, 3, 4, 7},   // the camp, the cliffs, the forest; the dome
        {5, 2, 6, 3},   // the submarine, the wharf, the harbour; the robot
        {1, 6, 13, 2},  // the pyramid, the temple, the mummies' cave; the guardian
        {2, 5, 10, 14}, // the grassland, the mothership, its flesh; the last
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
    // The game drops a Slug in from above itself (0EFB20: the Slug's first routine 086680 made, at +0x28 / +0x2C (16.16) x
    // in the world and y upwards, 0x1FF high, to fall to the ground and stand empty, to be jumped into). Called, a soldier
    // standing (024EE0, the routine's start) goes there that frame, and the Slug made (A0 at the end, 0EFB46) falls above him
    constexpr uint32_t kStandingPc = 0x024EE0, kDropSlugPc = 0x0EFB20, kSlugDroppedPc = 0x0EFB46;
    constexpr uint32_t kSlugCode = 0x086200, kSlugCodeEnd = 0x087000; // (the Slug's routines)
    constexpr uint32_t kScriptObject = 0x10044C; // (the mission's script: 015CE0)
    constexpr int kCalledWord = 32;   // (Board::featureWords: 1 for each side whose call waits)
    constexpr int kDroppingWord = 35; // (and the side, + 1, whose Slug is being made)
    bool SlugAbout(const Board &b) {
        for (uint32_t object = 0x1004FC; object < 0x106000; object += 0xB0) {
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
        // Made by the soldier, the Slug is linked to run after him (005814: after A6, +4 the one before, +8 the one after,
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
    // A vehicle's armour is its rider's word at +0x1C
    void InfiniteArmour(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t armour = kVehicle[side] + 0x1C;
            if (InStage(b) && Word(b, kVehicle[side]) != 0 && SWord(b, armour) > 0 && SWord(b, armour) < kFullArmour) {
                SetWord(b, armour, kFullArmour);
            }
        }
    }

    // ---- Loadout ----
    // As 021D68 gives a weapon picked up, without its sound
    void GiveWeapon(Board &b, int side, int weapon) {
        const uint32_t arms = kArms[side], entry = kWeaponTable + static_cast<uint32_t>(weapon) * 10;
        SetByte(b, arms + 3, static_cast<uint8_t>(weapon));
        SetByte(b, arms + 2, Rom(b, entry + 2));
        SetByte(b, arms + 1, 0);
        SetWord(b, arms + 0xA, static_cast<uint16_t>(RomWord(b, entry + 4)));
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
            const int weapon = Byte(b, kArms[side] + 3);
            const uint32_t shots = kArms[side] + 0xA;
            if (!Playing(b, side) || weapon < 2 || weapon > 16 || Word(b, shots) == 0xFFFF) {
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
            if (Playing(b, side) && Byte(b, kArms[side] + 5) < kFullGrenades) {
                SetByte(b, kArms[side] + 5, kFullGrenades);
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
    // (a game begins with the How to play, which A passes)
    constexpr uint64_t kUnseenFrom = 1100;
    int UnseenTo(Board &b, int stage, bool /*toBoss*/) {
        if (b.frame >= 4000 || (stage < 0 ? b.frame >= kUnseenFrom && InGame(b) : InStage(b))) {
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
        f.stages = {"Mission 1", "Mission 2", "Mission 3", "Mission 4", "Final Mission"};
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
        f.points = {"Checkpoint 1", "Checkpoint 2", "Checkpoint 3", "Boss"};
        f.atPoint = AtPlace;
        f.unseenTo = UnseenTo;
        f.weapons = {"Shotgun", "Rocket Launcher", "Flame Shot", "Heavy Machine Gun", "Laser Gun", "Enemy Chaser",
                     "Iron Lizard", "Drop Shot", "Super Grenade", "Thunder Cloud"};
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
        // (its sound program plays music for commands 20 to 30, as Metal Slug X's: to be checked)
        g.soundtrack = {Soundtrack::Driver::Nazca, 0x0084, 0, 0, 0x40, 0x06, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
