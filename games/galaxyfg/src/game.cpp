// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Galaxy Fight: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays. Most of
// that code is in the cartridge's second MB, at 200000.
//
//   101000, 101116   the fighters:
//     +04, +08       across the stage and the height off the ground (longs, in 1/256 pixel, 0 the stage's middle)
//     +0C            bit 0: facing left
//     +0E            what it is doing (its animation's number): under 27 standing, moving or jumping, 27 to 2A a guard, 2B to
//                    5E hit, down or getting up, from 5F an attack
//     +12            its picture's number (times 4)
//     +1C            its frame's record in the program: +10 the attack's kind (0 none), +12 how many times it can hit
//     +30            1 once its attack has hit; +32 the hits its attack has left
//     +3C            its life (a word, FFF0 full); +7E the rounds it has won
//   1012A8, 1013C0   what player 1 and player 2 have thrown: four of 46 bytes each, 00 (a word) nonzero while there
//   1019B6           for each side, from whose pictures its boxes are taken (four bytes apart; 0A and 0C later the two's thrown)
//   101230, 101234   the camera's place, across and up, as the fighters'; 10124C the zoom, less one (FF full size)
//   101258           1 while a round is fought
//   101252           the round's clock (a word, 9C12 down: 28F a second), and 1051B0 the seconds shown, counted from it (0062EA)
//   105C2C, 105C2D   7 while a side chooses its character
// A picture's boxes (2002CE) are six numbers: three where it can be hit, one unused here, its attack, and the one that pushes;
// each is a box of the table at 2E1B3A: from, how wide, from how far up, how high (0 none).
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x101000, kFighterSize = 0x116;
    constexpr uint32_t kThrown[] = {0x1012A8, 0x1013C0}, kThrownSize = 0x46, kThrownCount = 4;
    constexpr uint32_t kPictures = 0x1019B6, kCameraX = 0x101230, kCameraY = 0x101234, kZoom = 0x10124C, kFought = 0x101258, kClock = 0x1051B0, kTimeLeft = 0x101252;
    constexpr uint32_t kChoosing = 0x105C2C, kPlayerIn = 0x10FDB6, kUserMode = 0x10FDAF;
    // In a fighter's block (and what is thrown's)
    constexpr uint32_t kX = 0x04, kY = 0x08, kFacing = 0x0C, kDoing = 0x0E, kPicture = 0x12, kFrame = 0x1C, kHasHit = 0x30, kHitsLeft = 0x32, kLife = 0x3C,
                       kWon = 0x7E;
    // The program's tables
    constexpr uint32_t kBoxLists = 0x201478, kBoxTable = 0x2E1B3A;
    constexpr int kLifeFull = 0xFFF0, kTimeFull = 0x9C12;
    constexpr float kMiddleX = 160, kMiddleY = 112;

    uint32_t At(int player) {
        return kFighters + kFighterSize * static_cast<uint32_t>(player);
    }
    int Unsigned(const Board &b, uint32_t address) {
        return fight::Word(b, address) & 0xFFFF;
    }
    // (a place in 1/256 pixel)
    float Place(const Board &b, uint32_t address) {
        const uint32_t v = static_cast<uint32_t>(Unsigned(b, address)) << 16 | static_cast<uint32_t>(Unsigned(b, address + 2));
        return static_cast<float>(static_cast<int32_t>(v)) / 256.0f;
    }
    // The program, its second MB too
    uint8_t Rom(const Board &b, uint32_t address) {
        const size_t at = address >= 0x200000 && address < 0x300000 ? b.l.bankBase + (address & 0xFFFFF) : address;
        return at < b.program.size() ? b.program[at] : 0;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }
    uint32_t RomLong(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(RomWord(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(RomWord(b, address + 2) & 0xFFFF);
    }

    float Scale(const Board &b) {
        return static_cast<float>(fight::Word(b, kZoom) + 1) / 256.0f;
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && fight::Word(b, kFought) == 1 && fight::GameRunning(b, At(0));
    }

    void Add(std::vector<HitBox> &out, const Board &b, uint32_t at, uint32_t list, int slot, HitBox::Kind kind, int owner) {
        const int number = RomWord(b, list + 2 * static_cast<uint32_t>(slot)) & 0xFFFF;
        if (!number) {
            return;
        }
        const uint32_t box = kBoxTable + 8 * static_cast<uint32_t>(number);
        const float from = static_cast<float>(RomWord(b, box)), width = static_cast<float>(RomWord(b, box + 2));
        const float up = static_cast<float>(RomWord(b, box + 4)), height = static_cast<float>(RomWord(b, box + 6));
        const float x = Place(b, at + kX) - Place(b, kCameraX) + kMiddleX, y = kMiddleY + Place(b, kCameraY) - Place(b, at + kY);
        const float left = fight::Word(b, at + kFacing) & 1 ? x - from - width + 1 : x + from;
        HitBox found{left, y - up - height, left + width, y - up, kind};
        found.owner = static_cast<uint8_t>(owner);
        out.push_back(found);
    }
    uint32_t List(const Board &b, uint32_t at, uint32_t pictures) {
        const uint32_t lists = RomLong(b, kBoxLists + static_cast<uint32_t>(Unsigned(b, kPictures + pictures)));
        return RomLong(b, lists + static_cast<uint32_t>(Unsigned(b, at + kPicture)));
    }
    // (its attack: 2A6B58)
    bool Attacks(const Board &b, uint32_t at) {
        const uint32_t frame = static_cast<uint32_t>(Unsigned(b, at + kFrame)) << 16 | static_cast<uint32_t>(Unsigned(b, at + kFrame + 2));
        return !fight::Word(b, at + kHasHit) && Rom(b, frame + 0x10) && (Rom(b, frame + 0x12) || fight::Word(b, at + kHitsLeft));
    }

    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            const uint32_t at = At(p), list = List(b, at, 4 * static_cast<uint32_t>(p));
            for (int slot = 0; slot < 3; slot++) {
                Add(out, b, at, list, slot, HitBox::Hurt, p);
            }
            Add(out, b, at, list, 5, HitBox::Push, p);
            if (Attacks(b, at)) {
                Add(out, b, at, list, 4, HitBox::Attack, p);
            }
            for (uint32_t n = 0; n < kThrownCount; n++) {
                const uint32_t thrown = kThrown[p] + kThrownSize * n;
                if (fight::Word(b, thrown) && Attacks(b, thrown)) {
                    Add(out, b, thrown, List(b, thrown, p ? 0x0C : 0x0A), 4, HitBox::ShotAttack, p);
                }
            }
        }
    }

    // How far apart the fighters may be, 384 pixels (their distance in D2 as a step is allowed or not), at the farthest zoom,
    // B0: as much more as the wider picture shows of the stage there
    bool WideApart(M68K &c) {
        if (fight::WideArena(static_cast<Board &>(c.bus))) {
            constexpr uint32_t kMore = NeoVideo::kMargin * 2 * 256 / (0xB0 + 1) * 256;
            c.d[2] -= std::min(c.d[2], kMore);
        }
        return false;
    }

    // The model viewer (runtime/model.h). Each state of a fighter (+0E) is a script (the tables of each character's at 24F2DA,
    // and of the states from 200 at 24F4BA): words, how long and the picture (+12) held for it, until a 0 (round again), E000
    // and a state (on to that one) or F000 (the last picture stays), as 2A501A goes through it
    constexpr uint32_t kStates = 0x24F2DA, kHighStates = 0x24F4BA;
    // Each picture's record, a list a character, and what a record's byte 15 has a fighter make, a list a character from the
    // twelfth (24F4EA, 2A50B4)
    constexpr uint32_t kRecords = 0x24F4F4, kMakes = 0x2A5196;
    // The characters of the match and the stage (words, read as it is set up: 2AA3A4)
    constexpr uint32_t kPicked = 0x105C3C, kStage = 0x105C1E;
    constexpr uint32_t kEntered = 0x22, kLeft = 0x10, kNext = 0x14, kScript = 0x18, kSpeedX = 0x24, kSpeedY = 0x26, kDrawnAs = 0x34;
    constexpr int kCharacters = 12, kYacopu = 9, kPerList = 0x200, kHighCount = 0x80;
    constexpr size_t kMostSteps = 0x100;

    struct Step {
        uint16_t picture = 0;
        int time = 0;
        bool Same(const Step &o) const { return picture == o.picture; }
    };
    using Shown = model::Shown<Step>;
    uint32_t ScriptOf(const Board &b, int character, int list, int index) {
        const uint32_t tables = (list ? kHighStates : kStates) + 4u * static_cast<uint32_t>(character), table = RomLong(b, tables);
        if (character + 1 < kCharacters && RomLong(b, tables + 4) == table) {
            return 0; // (Yacopu's from 200 are the next one's, Rouwe's)
        }
        const uint32_t mine = table + 4u * static_cast<uint32_t>(index);
        // (the table goes on to the first script)
        const uint32_t script = index < (list ? kHighCount : kPerList) && mine < RomLong(b, table) ? RomLong(b, mine) : 0;
        return script > table && script < 0x300000 && !(script & 1) ? script : 0;
    }
    uint32_t RecordOf(const Board &b, int character, uint32_t picture) {
        return RomLong(b, RomLong(b, kRecords + 4u * static_cast<uint32_t>(character)) + picture);
    }
    // Whether a picture's record makes something that stays with the fighter (its kind 30)
    bool Brings(const Board &b, int character, uint32_t picture) {
        const uint32_t makes = Rom(b, RecordOf(b, character, picture) + 0x15);
        const uint32_t list = RomLong(b, kMakes + 4u * static_cast<uint32_t>(character + kCharacters));
        return makes && RomWord(b, RomLong(b, list + 4 * makes)) == 0x30;
    }
    // (a frame with nothing to see is a picture of the smallest size, or one far above the screen: its record, a list a
    // character at 02109E, begins with its size, across and down less one, and how far to the left and up it is from the feet)
    bool Drawn(const Board &b, int character, uint32_t picture) {
        const uint32_t record = RomLong(b, RomLong(b, 0x02109E + 4u * static_cast<uint32_t>(character)) + picture);
        return (Rom(b, record + 1) || RomWord(b, record + 2) > 1) && RomWord(b, record + 6) < 0x140;
    }
    // Whether a picture of Yacopu's is of him turning into another fighter: it is in the colours from the fifth on past his own
    // (the high byte of its record's word 8, or 0A in a record of the second kind), which are not his as he stands here
    bool Turned(const Board &b, int character, uint32_t picture) {
        const uint32_t record = RomLong(b, RomLong(b, 0x02109E + 4u * static_cast<uint32_t>(character)) + picture);
        const uint32_t kind = Rom(b, record);
        return character == kYacopu && kind && Rom(b, record + (kind == 1 ? 8 : 0xA)) >= 5;
    }
    Shown Expand(const Board &b, int character, uint32_t at) {
        Shown s;
        while (s.steps.size() < kMostSteps) {
            const int time = RomWord(b, at) & 0xFFFF;
            if (!time) {
                s.round = 0;
                break;
            }
            if (time >= 0xE000) {
                break;
            }
            s.steps.push_back({static_cast<uint16_t>(RomWord(b, at + 2)), std::clamp(time, 1, 250)});
            at += 4;
        }
        model::EndIfHeld(s);
        const bool drawn = std::any_of(s.steps.begin(), s.steps.end(), [&](const Step &step) { return Drawn(b, character, step.picture); });
        const bool turned = std::any_of(s.steps.begin(), s.steps.end(), [&](const Step &step) { return Turned(b, character, step.picture); });
        return drawn && !turned ? s : Shown{};
    }
    using States = model::Scripts<Step, ScriptOf, Expand, 2, kPerList>;

    void SetLong(Board &b, uint32_t address, uint32_t value) {
        fight::SetWord(b, address, static_cast<uint16_t>(value >> 16));
        fight::SetWord(b, address + 2, static_cast<uint16_t>(value));
    }
    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(Unsigned(b, address)) << 16 | static_cast<uint32_t>(Unsigned(b, address + 2));
    }
    // What the first fighter has thrown, put away (all of it, or only what flies off), as 2A4F7C puts it away
    void PutAway(Board &b, bool all) {
        for (uint32_t n = 0; n < kThrownCount; n++) {
            const uint32_t thrown = kThrown[0] + kThrownSize * n;
            if (const int kind = Unsigned(b, thrown); kind && (all || kind < 0x20)) {
                fight::SetWord(b, thrown, 0);
                fight::SetWord(b, Long(b, thrown + kDrawnAs), 0xFFFF);
            }
        }
    }
    // Holds a fighter in the standing state, a picture on it; the place it is drawn at made up for the step the picture's
    // record takes it (24F578)
    void Hold(Board &b, uint32_t at, uint32_t picture, uint32_t place) {
        const uint32_t record = RecordOf(b, Unsigned(b, at), picture);
        const int across = RomWord(b, record + 8), up = RomWord(b, record + 0xA);
        fight::SetWord(b, at + kDoing, 0);
        fight::SetWord(b, at + kEntered, 0);
        fight::SetWord(b, at + kLeft, 0x7F);
        fight::SetWord(b, at + kPicture, static_cast<uint16_t>(picture));
        fight::SetWord(b, at + kSpeedX, 0);
        fight::SetWord(b, at + kSpeedY, 0);
        SetLong(b, at + kX, place - static_cast<uint32_t>(across < 0 ? across : 0));
        SetLong(b, at + kY, static_cast<uint32_t>(up > 0 ? -up : 0));
    }
    void ShowFrame(Board &b, int character, uint32_t frame) {
        const uint32_t at = At(0);
        static uint32_t place = 0;
        static bool held = false;
        if (!frame) {
            if (held) { // (the standing state begun again)
                held = false;
                PutAway(b, true);
                SetLong(b, at + kX, place);
                SetLong(b, at + kY, 0);
                fight::SetWord(b, at + kDoing, 0);
                fight::SetWord(b, at + kEntered, 0xFFFF);
            }
            return;
        }
        if (!held) {
            held = true;
            place = Long(b, at + kX);
        }
        const int state = static_cast<int>(frame >> 12 & 0xFFF), step = static_cast<int>(frame & 0xFFF);
        const uint32_t script = ScriptOf(b, character, state / kPerList, state % kPerList);
        int brings = -1; // (the last step up to this one that brings something with it)
        for (int n = 0; n <= step; n++) {
            if (Brings(b, character, States::StepOf(b, character, (frame & ~0xFFFu) | static_cast<uint32_t>(n)).picture)) {
                brings = n;
            }
        }
        const uint32_t from = script + 4u * static_cast<uint32_t>(std::max(brings, 0));
        const bool another = Long(b, at + kScript) != script || Long(b, at + kNext) != from + 4;
        PutAway(b, another);
        Hold(b, at, States::StepOf(b, character, frame).picture, place);
        if (another) {
            SetLong(b, at + kScript, script);
            SetLong(b, at + kNext, from + 4);
            if (brings >= 0) { // (that step gone on to by the game itself: 2A501A)
                SetLong(b, at + kNext, from);
                fight::SetWord(b, at + kLeft, 1);
            }
        }
    }
    // A picture of the second fighter's with no boxes, not even the one that pushes (-1: none)
    int Boxless(const Board &b) {
        const uint32_t lists = RomLong(b, kBoxLists + static_cast<uint32_t>(Unsigned(b, kPictures + 4)));
        static uint32_t of = 0;
        static int found = -1;
        if (lists != of) {
            of = lists;
            found = -1;
            for (uint32_t picture = 0; picture < 0x2000 && found < 0; picture += 4) {
                const uint32_t list = RomLong(b, lists + picture);
                if (list < 0x1000 || list >= 0x300000) {
                    break;
                }
                bool none = true;
                for (uint32_t slot = 0; slot < 6; slot++) {
                    none = none && !RomWord(b, list + 2 * slot);
                }
                found = none ? static_cast<int>(picture) : -1;
            }
        }
        return found;
    }
    // The fighters' shadows, or what the water shows of them, are drawn in turn, the first's on even frames (0EE000, and
    // 0EDE28 on the stages where they lie flat): only the first's is, and only where the viewer wants it
    uint64_t g_viewed = ~0ull; // (the last frame of the viewer's)
    bool g_shadow = false;
    bool Viewed(const M68K &c) {
        return static_cast<const Board &>(c.bus).frame - g_viewed <= 1;
    }
    bool Undrawn(const M68K &c) {
        return Viewed(c) && (!g_shadow || (fight::Word(static_cast<const Board &>(c.bus), 0x10122C) & 1));
    }
    bool Shadow(M68K &c) {
        if (!Undrawn(c)) {
            return false;
        }
        Return(c);
        return true;
    }
    bool FlatShadow(M68K &c) {
        if (!Undrawn(c)) {
            return false;
        }
        c.pc = 0x0EDF16; // (past both)
        return true;
    }
    // A picture of being thrown has the fighter where the other holds it (2A5068): not so here
    bool Thrown(M68K &c) {
        if (!Viewed(c)) {
            return false;
        }
        Return(c);
        return true;
    }
    void Keep(Board &b, bool shadow) {
        g_viewed = b.frame;
        g_shadow = shadow;
        if (const int picture = Boxless(b); picture >= 0) {
            Hold(b, At(1), static_cast<uint32_t>(picture), Long(b, At(0) + kX) + 0x800);
        }
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Kazuma", "Rolf", "Juri", "Roomi", "Gunter", "Alvan", "G.Done", "Musafar", "Felden", "Yacopu", "Rouwe", "Bonus-kun"};
            m.stages = {"Kazuma's", "Rolf's", "Juri's", "Roomi's", "Gunter's", "Alvan's", "G.Done's", "Musafar's", "Felden's", "Yacopu's", "Rouwe's",
                        "Street at night"};
            m.choose = [](Board &b, int character, int stage) {
                if (fight::Byte(b, kChoosing) != 7 && fight::Byte(b, kChoosing + 1) != 7) {
                    fight::SetWord(b, kPicked, static_cast<uint16_t>(character));
                    fight::SetWord(b, kStage, static_cast<uint16_t>(stage));
                }
            };
            m.ready = Fighting;
            m.begin = [](Board &b) {
                SetLong(b, At(0) + kX, 0);
                fight::SetWord(b, At(0) + kFacing, 0);
            };
            m.keep = Keep;
            States::Fill(m);
            m.showFrame = ShowFrame;
            // (from 30 the second fighter's)
            m.kind = [](uint8_t palette) {
                return palette >= 0x10 && palette < 0x20 ? NeoVideo::Parts::Model : palette >= 0x30 && palette < 0x40 ? NeoVideo::Parts::Neither : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                x = static_cast<int>(Place(b, At(0) + kX) - Place(b, kCameraX) + kMiddleX);
                y = static_cast<int>(kMiddleY + Place(b, kCameraY));
            };
            return m;
        }();
        return d;
    }

    // The characters' colours: player 1's from 10 on, player 2's from 30 on. The body (and a few other palettes) is there twelve
    // times a set, in the light of each stage; what else a character has is the same everywhere and in both sets
    struct Lit {
        int character, row;
        uint32_t first, second;
    };
    constexpr Lit kLit[] = {
        {0, 0x0, 0x14A9E, 0x14C1E}, {0, 0x7, 0x14F1E, 0x14D9E}, {1, 0x0, 0x1509E, 0x1539E}, {1, 0x1, 0x1521E, 0x1551E}, {2, 0x0, 0x1569E, 0x1581E},
        {3, 0x0, 0x1599E, 0x15B1E}, {4, 0x0, 0x15C9E, 0x15E1E}, {4, 0x2, 0x15F9E, 0x1611E}, {5, 0x0, 0x1629E, 0x1641E}, {6, 0x0, 0x1659E, 0x1671E},
        {6, 0xD, 0x16A1E, 0x1689E}, {7, 0x0, 0x16B9E, 0x1731E}, {7, 0x1, 0x16D1E, 0x1749E}, {7, 0x2, 0x16E9E, 0x1761E}, {7, 0x3, 0x1701E, 0x1779E},
        {7, 0x4, 0x1719E, 0x1791E}};
    constexpr uint32_t kOthers[] = {0x17BBE, 0x17DBE, 0x17FBE, 0x183BE, 0x185BE, 0x187BE, 0x18BBE, 0x18DBE, 0x18FBE, 0x191BE, 0x1DBBE, 0x1DDBE};
    constexpr int kTwice = 9, kStageLights = 12;
    bool InLight(const Board &b, int character, int set, int row, int light, uint16_t out[]) {
        for (const Lit &l : kLit) {
            if (l.character == character && l.row == row) {
                return colours::InProgram(b, (set ? l.second : l.first) + 32 * static_cast<uint32_t>(light), out);
            }
        }
        return false;
    }
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c;
            c.sets = {"First", "Second"};
            c.setsOf = [](int character) { return character < 8 || character == kTwice ? 2 : 1; };
            c.palette = [](const Board &b, int character, int set, int row, uint16_t out[]) {
                const auto &seen = galaxyfg::kColourParts[static_cast<size_t>(character)];
                if (InLight(b, character, set, row, 0, out)) {
                    return true;
                }
                return std::any_of(seen.begin(), seen.end(), [&](const colours::Description::Part &p) { return p.row == row; }) &&
                       colours::InProgram(b, kOthers[character] + (character == kTwice && set ? 0x100u : 0u) + 32 * static_cast<uint32_t>(row), out);
            };
            c.lights = kStageLights;
            c.lit = InLight;
            c.firstPalette[0] = 0x10;
            c.firstPalette[1] = 0x30;
            c.parts = [](const Board &b, int character) { return colours::PartsOf(galaxyfg::kColourParts, TheColours().rows, b, character); };
            return c;
        }();
        return d;
    }

    fight::Facts Facts() {
        fight::Facts f;
        f.model = &Model();
        f.colours = &TheColours();
        // Its stages in the other games' fights, and theirs in its own (runtime/guest.h)
        static const guest::Stages stages = [] {
            guest::Stages t;
            // (the stage's palettes are from 80 on, what is in front of the fighters after them in the list)
            t.scenery = [](int, uint8_t palette) { return palette >= 0x80; };
            t.fighter = [](int sprite, uint8_t palette) { return sprite >= 236 && palette >= 0x10 && palette < 0x50; };
            // (what a wet ground shows of the fighters, under the stage's planes)
            t.onlyThere = [](int sprite, uint8_t palette) { return sprite < 52 && palette >= 0x10 && palette < 0x50; };
            t.endless = true;
            t.camera = [](const Board &b, guest::Camera &c) {
                c = {static_cast<int>(Place(b, kCameraX) - kMiddleX), -4096, 4096, std::max(0, static_cast<int>(Place(b, kCameraY)) - 80)};
            };
            // (the camera goes by as much as the two are past its limits at their side, 10123C and 101240, halved (2508F4): one
            // twice as far past it as the camera is to go, the other in the middle)
            t.aim = [](Board &b, int x, int) {
                const float camera = Place(b, kCameraX), far = static_cast<float>(x) + kMiddleX - camera;
                const float side = far >= 1 ? Place(b, 0x10123C) : far <= -1 ? Place(b, 0x101240) : 0;
                for (int p = 0; p < 2; p++) {
                    const uint32_t at = static_cast<uint32_t>(static_cast<int32_t>((camera + (side == 0 ? (p ? 40.0f : -40.0f) : (p == 0) == (far < 0) ? side + 2 * far : 0.0f)) * 256.0f));
                    fight::SetWord(b, At(p) + kX, static_cast<uint16_t>(at >> 16));
                    fight::SetWord(b, At(p) + kX + 2, static_cast<uint16_t>(at));
                }
            };
            t.floor = 192;
            t.tunes = {0x22, 0x27, 0x29, 0x2B, 0x2E, 0x31, 0x34, 0x36, 0x38, 0x3B, 0x3D, 0x3F};
            return t;
        }();
        f.stages = &stages;
        f.fighting = Fighting;
        f.selectAfterJoin = 2560; // (its How to play, then the select screen)
        f.selectClock = 0x10F2F9;
        f.selectClockFirst = 1;
        f.chosen = [](const Board &b, int p) { return fight::Byte(b, kChoosing + static_cast<uint32_t>(p)) != 7; };
        f.round = [](const Board &b) { return fight::Word(b, At(0) + kWon) + fight::Word(b, At(1) + kWon) + 1; };
        f.screenX = [](const Board &b, int p) { return static_cast<int>((Place(b, At(p) + kX) - Place(b, kCameraX)) * Scale(b) + kMiddleX); };
        f.airborne = [](const Board &b, int p) { return Place(b, At(p) + kY) > 0; };
        f.facingRight = [](const Board &b, int p) { return (fight::Word(b, At(p) + kFacing) & 1) == 0; };
        f.life = [](const Board &b, int p) { return Unsigned(b, At(p) + kLife); };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, At(p) + kLife, static_cast<uint16_t>(life)); };
        f.lifeFull = kLifeFull;
        f.clockValue = [](const Board &b) { return fight::Word(b, kClock); };
        // (never two frames the same: the round ends when it has stood still for 900, 200A26)
        f.holdClock = [](Board &b) { fight::SetWord(b, kTimeLeft, static_cast<uint16_t>(kTimeFull - (b.frame & 1))); };
        f.act = [](const Board &b, int p) {
            const int doing = Unsigned(b, At(p) + kDoing);
            return doing < 0x27 ? fight::Act::Free : doing < 0x2B ? fight::Act::Guard : doing < 0x5F ? fight::Act::Hit : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) { fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1); };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotAttack;
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            if (Scale(b) >= 1.0f) {
                return false;
            }
            z.scale = Scale(b);
            z.x = kMiddleX;
            z.y = kMiddleY;
            return true;
        };
        // The stage goes round every 64 columns, sprites 52 to 115 (the first 28 again after them): 32 are chained and shown,
        // their X written again line by line
        f.strip = {52, 143};
        f.strip.turn = 64;
        // (the first side's attack tried)
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x0EE000, "shadow", Shadow);
                AddHook(0x0EDE28, "flat shadow", FlatShadow);
                AddHook(0x2A5068, "held by the other", Thrown);
                AddHook(0x25081E, "wide walls", WideApart);
                AddHook(0x2A6B58, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6FB3, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
