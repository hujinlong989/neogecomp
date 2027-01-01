// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// 3 Count Bout (1993, SNK): facts for the fighting toolkit (runtime/fight.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of scripted matches, checked in the game's 68000 code):
//   0x107912, 0x107916 (u16) : the two wrestlers' blocks (in 0x100000-0x103FFF, wherever a block was free), 0 when there are none
//   0x1082CC (u16)           : FFFF until the match is decided; 0x1082CE (u16) then who won it (0 the first, 1 the second)
//   0x1082E8, 0x1082EC (u16) : each side's wrestler, FFFF while it is being chosen
//   0x10A19E (u16)           : the clock, minutes and seconds in BCD
//   0x104988, 0x10498C (u16) : the camera's place, across and down
//   In a block: +00 (u32) the routine it runs, +0A (u8) not 0 = something has met it this frame, +17 (u8) bit 0 = stopped by a
//   hit, +20 +24 +28 (u16) its place (across, depth, height: the ring's floor is 56), +3A (u8) bit 0 = it faces right, bit 1 =
//   upside down, +52 +54 (s16) a shift of its boxes, +84 +88 (u32) its attack's and its body's box, +92 (u8) not 0 = cannot be
//   hit, +A8 (u8) its side, bit 1 set for one the computer plays, +A9 (u8) life
//   0x1073B0, 0x107432       : what attacks and what can be hit this frame (lists of blocks, FFFF at their end), tested by 00C4F4
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    constexpr uint32_t kUserMode = 0x10FDAF, kFighters = 0x107912, kUndecided = 0x1082CC, kWinner = 0x1082CE, kChoices = 0x1082E8;
    constexpr uint32_t kClock = 0x10A19E, kCameraX = 0x104988, kCameraY = 0x10498C, kAttackers = 0x1073B0, kTargets = 0x107432;
    // In a block
    constexpr uint32_t kMet = 0x0A, kStopped = 0x17, kX = 0x20, kDepth = 0x24, kHeight = 0x28, kFaces = 0x3A, kShiftX = 0x52, kShiftY = 0x54;
    constexpr uint32_t kAttackBox = 0x84, kBodyBox = 0x88, kSafe = 0x92, kSide = 0xA8, kLife = 0xA9;
    constexpr int kThreeMinutes = 0x300; // (the clock, in decimal digits)
    constexpr int kFull = 0x48, kRing = 56;
    // The line of the picture that depth 0, height 0 is on
    constexpr int kBottom = 240;
    constexpr uint32_t kStreet = 0x107742; // (1: the match is on a street, 2: in the ring with the electricity)
    constexpr uint32_t kBoxTest = 0x00C4F4, kStands = 0x025C3E;

    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(b.program[address] << 8 | b.program[address + 1]);
    }
    uint32_t Block(const Board &b, int player) {
        return 0x100000u + static_cast<uint32_t>(fight::Word(b, kFighters + 4u * static_cast<uint32_t>(player)) & 0xFFFF);
    }
    bool IsBlock(uint32_t at) {
        return at > 0x100000 && at < 0x104000 && !(at & 0xFF);
    }

    bool Fighting(const Board &b) {
        if (fight::Byte(b, kUserMode) != 2 || !IsBlock(Block(b, 0)) || !IsBlock(Block(b, 1)) || !fight::GameRunning(b, Block(b, 0))) {
            return false;
        }
        // (the blocks stay from the attract mode's match and from one match to the next: undecided, its clock runs; decided,
        // the clock stays where it stopped until the next match's is set)
        const int clock = fight::Word(b, kClock) & 0xFFFF;
        return (fight::Word(b, kUndecided) & 0xFFFF) == 0xFFFF ? clock != 0 : clock < kThreeMinutes;
    }
    bool Chosen(const Board &b, int p) {
        return (fight::Word(b, kChoices + 4u * static_cast<uint32_t>(p)) & 0xFFFF) != 0xFFFF;
    }
    bool Selecting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && !Fighting(b) && (!Chosen(b, 0) || !Chosen(b, 1));
    }

    fight::Act ActOf(const Board &b, int p) {
        const uint32_t at = Block(b, p), does = Long(b, at);
        // (standing and walking)
        if (does >= kStands && does < 0x025D00) {
            return fight::Act::Free;
        }
        // (struck, knocked back, falling, down and getting up)
        if ((fight::Byte(b, at + kStopped) & 1) || (does >= 0x02361E && does < 0x023D00) || (does >= 0x028370 && does < 0x028480) ||
            (does >= 0x02925E && does < 0x029460) || (does >= 0x027300 && does < 0x0276C0) || does == 0x024A6C || does == 0x024DB4) {
            return fight::Act::Hit;
        }
        return fight::Act::Busy;
    }

    // A box as the game's test (00C2DA) takes it: across, in depth and in height, each from and to, by the block's place
    void Add(const Board &b, uint32_t at, uint32_t which, HitBox::Kind kind, int owner, std::vector<HitBox> &out) {
        const uint32_t box = Long(b, at + which);
        if (box < 0x0F4000 || box >= 0x100000) {
            return;
        }
        int x0 = RomWord(b, box) + fight::Word(b, at + kShiftX), x1 = RomWord(b, box + 2) + fight::Word(b, at + kShiftX);
        int y0 = RomWord(b, box + 8) + fight::Word(b, at + kShiftY), y1 = RomWord(b, box + 10) + fight::Word(b, at + kShiftY);
        const uint8_t faces = fight::Byte(b, at + kFaces);
        if (faces & 1) {
            const int t = x0;
            x0 = -x1, x1 = -t;
        }
        if (faces & 2) {
            const int t = y0;
            y0 = -y1, y1 = -t;
        }
        if (x1 <= x0 || y1 <= y0) {
            return;
        }
        const int x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
        const int y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kDepth) - fight::Word(b, at + kHeight);
        HitBox one{static_cast<float>(x + x0), static_cast<float>(y - y1), static_cast<float>(x + x1 + 1), static_cast<float>(y - y0 + 1), kind};
        one.owner = static_cast<uint8_t>(owner);
        out.push_back(one);
    }
    void Listed(const Board &b, uint32_t list, bool attacks, std::vector<HitBox> &out) {
        for (uint32_t n = 0; n < 60; n++) {
            const uint32_t low = static_cast<uint32_t>(fight::Word(b, list + 2 * n) & 0xFFFF), at = 0x100000u + low;
            if (low == 0xFFFF || !IsBlock(at)) {
                return;
            }
            if (fight::Byte(b, at + kMet) || (!attacks && fight::Byte(b, at + kSafe))) {
                continue;
            }
            const bool fighter = at == Block(b, 0) || at == Block(b, 1);
            const int owner = at == Block(b, 0) ? 0 : at == Block(b, 1) ? 1 : fight::Byte(b, at + kSide) & 1;
            Add(b, at, attacks ? kAttackBox : kBodyBox, attacks ? (fighter ? HitBox::Attack : HitBox::ShotAttack) : (fighter ? HitBox::Hurt : HitBox::ShotHurt),
                owner, out);
        }
    }
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        Listed(b, kTargets, false, out);
        Listed(b, kAttackers, true, out);
    }

    // The model viewer (runtime/model.h). What an object does names a record of 14 at 01CA7C (01CA5E): where the animation's
    // number is by the character (+A2 of its block), then its boxes'. An animation (001AE4) is 8 longs at 050000, and on into the
    // next's: a frame's flags (8000 the last, and round again; 4000 the last, held) and time (5 bits, by the table at 001CCE, and
    // more for the whole of it, 04E000), and its picture; at 070000 two bytes a frame, how far from the block it is drawn, across
    // and up (twice as far with 20 in the flags)
    constexpr uint32_t kActions = 0x01CA7C, kActionsEnd = 0x01F3BC, kActionSpace = 20;
    constexpr uint32_t kFrames = 0x050000, kPictures = 0x090000, kTimes = 0x001CCE, kSlower = 0x04E000, kPlaces = 0x070000, kAnimate = 0x001AE4;
    constexpr uint32_t kNextFrame = 0x001B20;
    constexpr uint32_t kDraw = 0x003E8C, kDrawn = 0x104548; // (what is to be drawn: blocks, FFFF at the end)
    constexpr uint32_t kStage = 0x10A1D6, kNothing = 0x001CCC; // (an rts)
    // In a block
    constexpr uint32_t kOwner = 0x14, kMoves = 0x17, kKind = 0xA2, kTurned = 0x3A, kNumber = 0x40, kFrame = 0x42, kSlow = 0x44;
    constexpr uint32_t kFlags = 0x46, kTop = 0x4E, kRows = 0x51, kAcross = 0x52, kUp = 0x54, kItsBoxes = 0x5C;
    constexpr int kMask = 0x1D, kShadow = 0x1E;
    constexpr int kPerList = 176, kMiddle = 0x354, kFar = 40; // (the ring's middle; and a move's most, across or up)
    // (the characters' numbers in the tables, by their places at the select screen: 3 to 5 are nobody's)
    constexpr uint8_t kNumbers[] = {0, 1, 2, 6, 7, 8, 9, 10, 11, 12};

    // (by the places they show, named as its stage select has them; the numbers left out are one of these again)
    constexpr uint8_t kStages[] = {0, 1, 2, 3, 5};

    struct Step {
        uint32_t picture = 0, frame = 0;
        int time = 0;
        bool carried = false;
        bool Same(const Step &o) const { return picture == o.picture; }
    };
    using Shown = model::Shown<Step>;
    // (an animation's number and one: 0 is Terry Rogers's standing, and nobody else's anything)
    uint32_t ScriptOf(const Board &b, int character, int list, int index) {
        const uint32_t at = kActions + kActionSpace * static_cast<uint32_t>(list * kPerList + index);
        if (at >= kActionsEnd) {
            return 0;
        }
        const uint32_t table = model::RomLong(b, at);
        if (table < kActionsEnd || table >= 0x023000) {
            return 0;
        }
        // (a table that has numbers for the characters there are not is by something else, and not theirs)
        for (uint32_t n = 3; n < 6; n++) {
            if (model::RomWord(b, table + 2 * n)) {
                return 0;
            }
        }
        const uint32_t number = model::RomWord(b, table + 2u * kNumbers[character]);
        if (number && number == model::RomWord(b, table) && number == model::RomWord(b, table + 2) && number == model::RomWord(b, table + 4)) {
            return 0; // (one for all: a chair, a mark or the like)
        }
        return number < 0x1000 && (number || (!character && at == kActions)) ? number + 1 : 0;
    }
    // Whether any of a picture is drawn in a palette (001D42, 001D86). The records are at 090000, by the longs at their beginning:
    // three words, the kind, then for each of its tiles two words, the tile and its palette (0); the palette's word, then the tiles'
    // (1); a word, then the palette and the tile in one (2); or a word, the palette's, then the tiles' bytes (3)
    bool DrawnIn(const Board &b, uint32_t picture, uint32_t palette) {
        const uint32_t at = kPictures + model::RomLong(b, kPictures + 4 * picture), kind = model::RomWord(b, at + 6);
        if (kind == 1 || kind == 3) {
            return model::RomWord(b, at + 6 + 2 * ((kind + 1) / 2)) >> 8 == palette;
        }
        const uint32_t tiles = static_cast<uint32_t>(b.program[at + 4]) * b.program[at + 5];
        for (uint32_t n = 0; n < tiles; n++) {
            const uint32_t one = model::RomWord(b, at + (kind ? 10 + 2 * n : 8 + 4 * n));
            if (kind ? one >> 8 == palette && (one & 0xFF) : one && model::RomWord(b, at + 10 + 4 * n) >> 8 == palette) {
                return true;
            }
        }
        return false;
    }
    Shown Expand(const Board &b, int character, uint32_t script) {
        constexpr uint8_t kPalettes[] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x15, 0x16, 0x16, 0x17};
        Shown s;
        const uint32_t number = script - 1;
        bool carried = false;
        for (uint32_t n = 0; n < 64; n++) {
            const uint32_t at = kFrames + 32 * number + 4 * n, flags = model::RomWord(b, at);
            const int time = static_cast<int8_t>(b.program[kTimes + (flags & 0x1F)]) + b.program[kSlower + number];
            // (a throw has an animation for whoever is thrown, by who throws: a picture without the wrestler's own colours is another's,
            // or nothing)
            if (DrawnIn(b, model::RomWord(b, at + 2), kPalettes[character])) {
                s.steps.push_back({model::RomWord(b, at + 2) + 1, n, (time & 0xFF) + 1});
            }
            // (held and thrown, it goes from where the other one takes it to where it lands, up to 224 across and 166 up: far
            // from its own place, which no move of its own is)
            carried |= std::abs(static_cast<int8_t>(b.program[kPlaces + 16 * number + 2 * n]) * (flags & 0x20 ? 2 : 1)) > kFar;
            if (flags & 0xC000) {
                s.round = flags & 0x8000 ? 0 : -1;
                break;
            }
        }
        for (Step &step : s.steps) {
            step.carried = carried;
        }
        return s;
    }
    using States = model::Scripts<Step, ScriptOf, Expand, 3, kPerList>;

    // What the viewer wants, for the hooks: good only until the frame after the one it was asked in
    struct Wanted {
        uint64_t viewed = 0; // the frame after which
        int character = 0;
        uint32_t frame = 0;
        bool shadow = false;
    } g_wanted;
    // An object's animation about to go on (A6 the object): the first wrestler's as chosen, from the frame before, with no boxes
    bool Animate(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t at = c.a[6] & 0xFFFFFF;
        if (b.frame > g_wanted.viewed || !g_wanted.frame || at != Block(b, 0)) {
            return false;
        }
        const Step step = States::StepOf(b, g_wanted.character, g_wanted.frame);
        const uint32_t action = g_wanted.frame >> 12 & 0xFFF;
        const uint32_t script = ScriptOf(b, g_wanted.character, static_cast<int>(action) / kPerList, static_cast<int>(action) % kPerList);
        if (!step.picture || !script) {
            return false;
        }
        fight::SetByte(b, at + kMoves, static_cast<uint8_t>(fight::Byte(b, at + kMoves) & ~7)); // (nor does it move the block)
        fight::SetWord(b, at + kNumber, static_cast<uint16_t>(script - 1));
        fight::SetWord(b, at + kFrame, static_cast<uint16_t>(step.frame - 1));
        fight::SetWord(b, at + kSlow, 0);
        fight::SetWord(b, at + kFlags, 0);
        fight::SetWord(b, at + kItsBoxes, 0xFFFF);
        fight::SetWord(b, at + kItsBoxes + 2, 0xFFFF);
        c.pc = kNextFrame;
        return true;
    }
    // The objects about to be drawn: without the second wrestler and what is his, and of the first one's things with his mask or hair
    // (an object of its own for four of them, 013318) and, with the stage, his shadow (013466)
    bool Draw(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed) {
            return false;
        }
        const auto low = [&](int player) { return static_cast<int>(Block(b, player) & 0xFFFF); };
        const bool carried = g_wanted.frame && States::StepOf(b, g_wanted.character, g_wanted.frame).carried;
        // (a picture's top is over its place, its tiles down from there: up as far as has them on the floor)
        const uint32_t one = Block(b, 0);
        const int floor = std::max(0, 16 * fight::Byte(b, one + kRows) - fight::Word(b, one + kTop));
        uint32_t to = kDrawn;
        for (uint32_t from = kDrawn; from < kDrawn + 0x100; from += 2) {
            const int at = fight::Word(b, from) & 0xFFFF;
            if (at == 0xFFFF) {
                break;
            }
            const int owner = fight::Word(b, 0x100000u + static_cast<uint32_t>(at) + kOwner) & 0xFFFF;
            const int kind = fight::Word(b, 0x100000u + static_cast<uint32_t>(at) + kKind);
            if (at != low(1) && owner != low(1) && (owner != low(0) || kind == kMask || (g_wanted.shadow && kind == kShadow))) {
                fight::SetWord(b, to, static_cast<uint16_t>(at));
                to += 2;
                // (one who is held or thrown stays in his place, on the floor, and the mask with him)
                const uint32_t block = 0x100000u + static_cast<uint32_t>(at);
                if (g_wanted.frame && (at == low(0) || owner == low(0))) {
                    fight::SetWord(b, block + kAcross, static_cast<uint16_t>(carried ? 0 : fight::Word(b, block + kAcross)));
                    // (a mask upside down goes down by it: the game has none of this in a throw, where it moves the block instead)
                    const int up = std::min<int>(fight::Word(b, block + kUp), carried ? floor : kFar);
                    fight::SetWord(b, block + kUp, static_cast<uint16_t>(kind == kMask && (fight::Byte(b, block + kTurned) & 2) ? -up : up));
                }
            }
        }
        fight::SetWord(b, to, 0xFFFF);
        return false;
    }
    void SetStanding(Board &b, int player) {
        fight::SetWord(b, Block(b, player), static_cast<uint16_t>(kStands >> 16));
        fight::SetWord(b, Block(b, player) + 2, static_cast<uint16_t>(kStands & 0xFFFF));
    }
    void ShowFrame(Board &b, int character, uint32_t frame) {
        static int x = 0, depth = 0;
        const uint32_t at = Block(b, 0);
        if (frame && !g_wanted.frame) {
            x = fight::Word(b, at + kX);
            depth = fight::Word(b, at + kDepth);
        }
        if (frame || g_wanted.frame) {
            fight::SetWord(b, at + kX, static_cast<uint16_t>(x));
            fight::SetWord(b, at + kDepth, static_cast<uint16_t>(depth));
        }
        if (!frame != !g_wanted.frame) {
            SetStanding(b, 0); // (from its beginning)
        }
        g_wanted.frame = frame;
        g_wanted.character = character;
    }
    // The second wrestler where the first is (the view keeps to the middle of the two), doing nothing: not to be caught
    void Keep(Board &b, bool shadow) {
        g_wanted.viewed = b.frame + 1;
        g_wanted.shadow = shadow;
        const uint32_t one = Block(b, 0), two = Block(b, 1);
        fight::SetWord(b, two + kX, static_cast<uint16_t>(fight::Word(b, one + kX)));
        fight::SetWord(b, two + kDepth, static_cast<uint16_t>(fight::Word(b, one + kDepth)));
        fight::SetWord(b, two, static_cast<uint16_t>(kNothing >> 16));
        fight::SetWord(b, two + 2, static_cast<uint16_t>(kNothing & 0xFFFF));
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Terry Rogers", "Roy Wilson", "The Red Dragon", "The Gandhara", "Leo Bradley", "Big Bomberder", "Gochack Bigbomb", "Blubber Man",
                            "Blues Hablam", "Master Barnes"};
            m.stages = {"Title Match", "Street Match 1", "Title Match (blue ring)", "Death Match", "Street Match 2"};
            m.choose = [](Board &b, int character, int stage) {
                if (Chosen(b, 0) && Chosen(b, 1)) {
                    fight::SetWord(b, kChoices, kNumbers[character]);
                    fight::SetWord(b, kStage, kStages[stage]);
                }
            };
            m.ready = Fighting;
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                fight::SetWord(b, Block(b, 0) + kX, kMiddle);
            };
            m.keep = Keep;
            m.largeLift = 64;
            States::Fill(m);
            m.showFrame = ShowFrame;
            m.kind = [](uint8_t palette) { return palette >= 0x10 && palette < 0x20 ? NeoVideo::Parts::Model : NeoVideo::Parts::Stage; };
            m.anchor = [](const Board &b, int &x, int &y) {
                const uint32_t at = Block(b, 0);
                x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
                y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kDepth) - fight::Word(b, at + kHeight);
            };
            return m;
        }();
        return d;
    }

    // The characters' colours: everyone's on the board all the time, a set each
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c = colours::Standing<g3countb::kColourParts,
            [](uint8_t palette, [[maybe_unused]] int set) { return palette; },
            [](uint8_t palette) { return 0x0F7786 + 32u * palette; }>({"Colours"});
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
            // (the wrestlers' palettes are 10 to 1F; 3A is their shadows', 3F and 76 the marks under them, 29 and 3E what lies
            // about to be picked up)
            t.scenery = [](int, uint8_t palette) {
                return palette >= 0x20 && palette != 0x29 && palette != 0x3A && palette != 0x3E && palette != 0x3F && palette != 0x76;
            };
            t.fighter = [](int, uint8_t palette) { return palette >= 0x10 && palette < 0x20; };
            // (as much of the way as is in the ring, its floor 56 high, or on a street between what is parked and piled up at its
            // ends: from 0 to 05C0, and to 02C0, it goes on to the public and over the cars)
            t.camera = [](const Board &b, guest::Camera &c) {
                const int place = fight::Word(b, kStreet), up = fight::Word(b, kCameraY);
                c = place == 1   ? guest::Camera{0, 192, 512, up}
                    : place == 2 ? guest::Camera{0, 220, 460, up - 48}
                                 : guest::Camera{0, 592, 880, up - 48};
                c.x = fight::Word(b, kCameraX);
                c.up = std::max(0, c.up);
            };
            // (the camera is at the middle of the two, as fast as +2D of 10A030 lets it, below 0 at once: 02EA84)
            t.aim = [](Board &b, int x, int) {
                fight::SetByte(b, 0x10A05D, 0x80);
                for (int p = 0; p < 2; p++) {
                    if (const uint32_t at = Block(b, p); IsBlock(at)) {
                        fight::SetWord(b, at + kX, static_cast<uint16_t>(x + 160 + (p ? 24 : -24)));
                    }
                }
            };
            t.floor = 192;
            t.tunes = {0x22, 0x23, 0x26, 0x32};
            return t;
        }();
        f.stages = &stages;
        f.selectClock = 0x100AB0;
        f.selectAfterJoin = 760;
        f.selecting = Selecting;
        f.chosen = Chosen;
        // (the game itself keeps 512 pixels of the stage in the sprites, some 80 past each edge of the screen: there is only
        // the view to place, at the stage's ends)
        f.stageAtPicture = true;
        f.boardsWalls = true;
        f.stageColumns = [](Board &b) { b.video.viewLeft = b.video.SettledView(); };
        f.fighting = Fighting;
        // (a match is one fall)
        f.round = [](const Board &) { return 1; };
        f.screenX = [](const Board &b, int p) { return fight::Word(b, Block(b, p) + kX) - fight::Word(b, kCameraX); };
        f.airborne = [](const Board &b, int p) {
            const int height = fight::Word(b, Block(b, p) + kHeight);
            return height != 0 && height != kRing;
        };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, Block(b, p) + kFaces) & 1) != 0; };
        // (a match is won by a count of three, a submission or on time, whatever life is left: the loser's reads as none)
        f.life = [](const Board &b, int p) {
            const int life = IsBlock(Block(b, p)) ? fight::Byte(b, Block(b, p) + kLife) : 0;
            if ((fight::Word(b, kUndecided) & 0xFFFF) == 0xFFFF) {
                return std::max(life, 1);
            }
            return fight::Word(b, kWinner) == p ? std::max(life, 1) : 0;
        };
        f.setLife = [](Board &b, int p, int life) { fight::SetByte(b, Block(b, p) + kLife, static_cast<uint8_t>(life)); };
        f.lifeFull = kFull;
        f.clockValue = [](const Board &b) { return fight::Word(b, kClock) & 0xFFFF; };
        f.holdClock = [](Board &b) {
            if (fight::Word(b, kClock) > 0 && fight::Word(b, kClock) < 0x0300) {
                fight::SetWord(b, kClock, 0x0300);
            }
        };
        f.act = ActOf;
        // (the computer's routines are 02C4FA to 02D700: one that runs any of them stands instead, as a person's does)
        f.givenToPerson = [](Board &b, int p) {
            const uint32_t at = Block(b, p), does = Long(b, at);
            if (!IsBlock(at)) {
                return;
            }
            fight::SetByte(b, at + kSide, static_cast<uint8_t>(p));
            if (does >= 0x02C4FA && does < 0x02D700) {
                fight::SetWord(b, at, static_cast<uint16_t>(kStands >> 16));
                fight::SetWord(b, at + 2, static_cast<uint16_t>(kStands & 0xFFFF));
            }
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack;
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBoxTest, "boxes tested", fight::BoxesTested);
                AddHook(kAnimate, "frame chosen", Animate);
                AddHook(kDraw, "drawn or not", Draw);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5B10, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
