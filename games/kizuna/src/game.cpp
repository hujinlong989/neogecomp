// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Kizuna Encounter: its facts for the training mode (runtime/fight.h).
//
// Where Kizuna Encounter keeps its fighters, their life, state and boxes, the clock and the camera: found in the game's
// own memory and code as it runs here. peon2's fbneo-training-mode (games/kizuna) gave the starting points, a
// description of where the two fighters' life and the clock are (no code taken); the rest was found in the game's code.
//
// The game's work RAM base (its a5) is 108000. Its objects are blocks of 100 bytes from 100000, the two fighters' at
// 108200 and 108400 (200 each): a block's first long is its routine and the 8 bytes at +10 its name ("FIGHTER1",
// "RELIEFP1" for the partner who waits; the first byte 0: the block is free). What it keeps:
//   108110           what the game is doing: "GAME" a fight, "SELECT" the select screens (How to play with them)
//   1088E8, 1088E9   each side a person's (FF), else the computer's
//   1088EC, 1088ED   each side's first fighter, and 1088EE, 1088EF the second: FF until chosen at the select screen
//   1088F2, 1088F6   the fighters' blocks (a long each, negative with no fight on); 1088FA, 1088FE those a person plays
//   10892A, 10892C   the clock: its seconds (BCD, counted while 99 or less, 00EDCE) and the frames left of the second, of
//                    the 1080E0 each has
//   10965A, 10965E   the camera: the screen's left edge and how far it has risen; 10966A, 10966C the zoom across and
//                    down (FF full size); 10966E, 109670 the place in the stage the zoom is about
//   10E50C, 10E50E   the objects whose boxes are to be tested this frame: how many, and the low word of each
//   10EE7A           at the order select: bits 0 and 1 set as each side has chosen who begins; bit 7 the selects are on
// In a fighter's block (and in any object's with boxes):
//   0C  bits 4 and 5 set once its attack has landed (it is tested no more); 0E bit 6 its body pushes nothing;
//   0F  bit 1 facing left, bit 2 upside down; 1C whose it is (1 and 2 a person's side 1 and 2, 4 and 8 a computer's; more
//       bits for what is no fighter: A0 the partners);
//   20, 21  what it is doing: 00 standing, walking, jumping, guarding and the like, 01 an attack, 02 a special one, 04
//       hit; 24 x, 28 its height, 2C how far towards the back of the stage; 30, 32 its size across and up (FF full);
//   72  how many boxes (the low three bits) and what they may meet; 74 where they are in the program, 6 bytes each: the
//       type, the strength, left, right, bottom and top from the object's place in steps of 4 pixels, signed, across as
//       for one facing right;
//   E2, E6  its controls and their history: 108956 and 108988 for player 1, 8 and 42 on for player 2, others of the computer's
//   7E  the type of the attack that has just hit it (0 none)
//   101 bit 1 it may act; 107 bit 5 reeling from an attack guarded; 10F what its state is: bit 7 in the air, bit 6
//       crouching, bit 5 hit, bit 4 guarding;
//   112 life (C0 full; its special moves' strongest come at 60 and under, 02D9D2), 114 as shown, 190 as last seen;
//   1B6, 14E, 17C   the partner's life, and as shown
// The game has no power gauge: what a fighter may do depends on its life alone.
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/model.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace neogecomp {

namespace {
    constexpr uint32_t kUserMode = 0x10FDAF, kTask = 0x108110;
    constexpr uint32_t kFirst = 0x1088EC, kSecond = 0x1088EE, kBlocks = 0x1088F2, kPeoplesBlocks = 0x1088FA;
    constexpr uint32_t kClock = 0x10892A, kClockFrames = 0x10892C, kSecond60 = 0x1080E0;
    constexpr uint32_t kCameraX = 0x10965A, kCameraY = 0x10965E, kZoom = 0x10966A, kZoomX = 0x10966E, kZoomY = 0x109670;
    constexpr uint32_t kTestedCount = 0x10E50C, kTestedList = 0x10E50E, kOrderChosen = 0x10EE7A;
    // In a block
    constexpr uint32_t kName = 0x10, kSpent = 0x0C, kNoBody = 0x0E, kFlips = 0x0F, kSide = 0x1C, kDoing = 0x20;
    constexpr uint32_t kX = 0x24, kHeight = 0x28, kDepth = 0x2C, kSizeX = 0x30, kSizeY = 0x32, kBoxes = 0x72, kBoxList = 0x74, kStruck = 0x7E;
    constexpr uint32_t kMayAct = 0x101, kGuarded = 0x107, kStateIs = 0x10F;
    constexpr uint32_t kLife = 0x112, kLifeShown = 0x114, kLifeSeen = 0x190, kPartner = 0x1B6, kPartnerShown = 0x14E, kControls = 0xE2, kHistory = 0xE6;
    constexpr int kFull = 0xC0;
    // The routine that ends an object (0130E0)
    constexpr uint32_t kEndObject = 0x0130E0;
    // The line of the picture the stage's height 0 is on
    constexpr int kBottom = 240;

    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    void SetLong(Board &b, uint32_t address, uint32_t value) {
        fight::SetWord(b, address, static_cast<uint16_t>(value >> 16));
        fight::SetWord(b, address + 2, static_cast<uint16_t>(value));
    }
    uint32_t Block(int player) {
        return 0x108200u + 0x200u * static_cast<uint32_t>(player);
    }
    bool Named(const Board &b, uint32_t at, const char *name) {
        return std::memcmp(&b.ram[at & 0xFFFF], name, std::strlen(name)) == 0;
    }
    // (the program as the 68000 sees it: its first MB at 000000, its second at 200000)
    uint8_t ProgramByte(const Board &b, uint32_t address) {
        if (address >= 0x200000) {
            address -= 0x100000;
        }
        return address < b.program.size() ? b.program[address] : 0;
    }

    bool Fighting(const Board &b) {
        if (fight::Byte(b, kUserMode) != 2 || !Named(b, kTask, "GAME") || !fight::GameRunning(b, Block(0))) {
            return false;
        }
        return Long(b, kBlocks) == Block(0) && Long(b, kBlocks + 4) == Block(1) && Named(b, Block(0) + kName, "FIGHTER1") &&
               Named(b, Block(1) + kName, "FIGHTER2");
    }
    // (the select screens have their own FF for a fighter not chosen yet only once they are on: How to play comes before)
    bool Selecting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && Named(b, kTask, "SELECT") && (fight::Byte(b, kOrderChosen) & 0x80);
    }
    bool TeamChosen(const Board &b, int p) {
        return fight::Byte(b, kFirst + static_cast<uint32_t>(p)) != 0xFF && fight::Byte(b, kSecond + static_cast<uint32_t>(p)) != 0xFF;
    }

    fight::Act ActOf(const Board &b, int p) {
        const uint32_t at = Block(p);
        const uint8_t kind = fight::Byte(b, at + kDoing), state = fight::Byte(b, at + kDoing + 1), is = fight::Byte(b, at + kStateIs);
        // (hit, falling, lying down and getting up)
        if (is & 0x20) {
            return fight::Act::Hit;
        }
        if (fight::Byte(b, at + kMayAct) & 2) {
            return fight::Act::Free;
        }
        if (kind == 4) {
            return fight::Act::Hit;
        }
        if (kind != 0) {
            return fight::Act::Busy;
        }
        // (a guard raised against an attack still to come can be left at any moment: free until one is guarded)
        if (is & 0x10) {
            return (fight::Byte(b, at + kGuarded) & 0x20) ? fight::Act::Guard : fight::Act::Free;
        }
        // (the jumps, 13 to 17, 19 and 1A, and the hops 1E to 20: an attack can be begun from them. The rest is the
        // dodges, 1C and 1D, the change of partners, 22 and 2A, and the poses before and after a fight)
        return (state >= 0x13 && state <= 0x1A) || (state >= 0x1E && state <= 0x20) ? fight::Act::Free : fight::Act::Busy;
    }

    // The boxes the game tests this frame, as its own test (0208E4) takes them: each object of its list against each other
    // one of the other side, no further apart than 8 in depth. An attack (types 10 and up) meets a body's types but 1 and
    // 3; 33 meets nothing. 27 feels for a body to take hold of, types 1 and 5 alone: every fighter free to act has it out
    // in every frame, and a direction and C throws where it met one in the frame before (so it is no throw tried, and is
    // left out: drawn, or taken for an attack, it would be there all the time). Two bodies' first boxes push each other
    // away
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        const int count = std::min(fight::Word(b, kTestedCount) & 0xFFFF, 128);
        // (the list is emptied as it is tested: after the frame, what it held then is there still, the fighters first)
        const int total = count ? count : 2;
        for (int n = 0; n < total; n++) {
            const uint32_t at = count ? 0x100000u + static_cast<uint32_t>(fight::Word(b, kTestedList + 2u * static_cast<uint32_t>(n)) & 0xFFFF) : Block(n);
            const int boxes = fight::Word(b, at + kBoxes) & 7;
            const uint32_t list = Long(b, at + kBoxList);
            if (at >= 0x10F000 || !boxes || list + 6u * static_cast<uint32_t>(boxes) > 0x300000 || fight::Byte(b, at + kName) == 0) {
                continue;
            }
            const int side = fight::Word(b, at + kSide) & 0xF;
            const int owner = (side & 5) ? 0 : 1;
            const bool fighter = at == Block(owner);
            const uint32_t other = Block(1 - owner);
            if (!fighter && std::abs(fight::Word(b, at + kDepth) - fight::Word(b, other + kDepth)) >= 8) {
                continue;
            }
            const uint8_t flips = fight::Byte(b, at + kFlips), what = fight::Byte(b, at + kBoxes + 1);
            const bool spent = (fight::Byte(b, at + kSpent) & 0x30) != 0, struck = fight::Byte(b, at + kStruck) != 0;
            const int sizeX = fight::Byte(b, at + kSizeX) + 1, sizeY = fight::Byte(b, at + kSizeY) + 1;
            const int x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
            const int y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kHeight) - (fight::Word(b, at + kDepth) >> 1);
            for (int i = 0; i < boxes; i++) {
                const uint32_t one = list + 6u * static_cast<uint32_t>(i);
                const uint8_t type = ProgramByte(b, one);
                auto part = [&](uint32_t k, int size) { return (static_cast<int8_t>(ProgramByte(b, one + k)) * 4 * size) >> 8; };
                int x0 = part(2, sizeX), x1 = part(3, sizeX), y0 = part(4, sizeY), y1 = part(5, sizeY);
                if (flips & 2) {
                    const int t = x0;
                    x0 = -x1, x1 = -t;
                }
                if (flips & 4) {
                    const int t = y0;
                    y0 = -y1, y1 = -t;
                }
                auto add = [&](HitBox::Kind kind) {
                    if (x1 <= x0 || y1 <= y0) {
                        return;
                    }
                    HitBox box{static_cast<float>(x + x0), static_cast<float>(y - y1), static_cast<float>(x + x1 + 1), static_cast<float>(y - y0 + 1), kind};
                    box.owner = static_cast<uint8_t>(owner);
                    out.push_back(box);
                };
                if (type >= 0x10) {
                    if (spent || type == 0x33 || type == 0x27) {
                        continue;
                    }
                    add(fighter ? HitBox::Attack : HitBox::ShotAttack);
                    // (72 bit 3: another such attack can meet it)
                    if (!fighter && (what & 8)) {
                        add(HitBox::ShotHurt);
                    }
                    continue;
                }
                if (fighter && i == 0 && !(fight::Byte(b, at + kNoBody) & 0x40)) {
                    add(HitBox::Push);
                }
                // (just hit, or 0E bit 7, nothing more meets it)
                if (struck || type == 3 || (fight::Byte(b, at + kNoBody) & 0x80)) {
                    continue;
                }
                if (type != 1) {
                    add(fighter ? HitBox::Hurt : HitBox::ShotHurt);
                }
                if (fighter && (type == 1 || type == 5) && !(fight::Byte(b, at + kStateIs) & 0x20)) {
                    add(HitBox::Throwable);
                }
            }
        }
    }

    // --- the model viewer (runtime/model.h) ---
    // An animation is begun by its number (+22, and bit 0 of +0E) and stepped at 013700: the character's table of words
    // (069118) gives a bank (its top four bits) and a number in it, and the bank (080000) where that one's frames are. A
    // frame (0139EA): its flags (bits 0 and 1 how the animation goes on, bits 2 and 3 how many pictures), its time, a word
    // a picture, two bytes a picture for its place, a word whose low five bits are something done as it comes up, and the
    // boxes, then what that something needs. +44 is where the next one is, +94 the one shown
    constexpr uint32_t kActions = 0x069118, kBanks = 0x080000;
    constexpr uint32_t kStand = 0x034EA6, kDraw = 0x03E13C, kNothing = 0x03E148, kShadow = 0x03E0B0; // (routines: standing begun; stepped and drawn, no more; an `rts`; a fighter's shadow)
    constexpr int kModelFrames = 0x80, kActionCount = 0x1E0;
    constexpr uint32_t kSelectClock = 0x106FC4; // (in the block of the select screens' "TIMECHK")

    uint32_t ProgramWord(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(ProgramByte(b, at)) << 8 | ProgramByte(b, at + 1);
    }
    uint32_t ProgramLong(const Board &b, uint32_t at) {
        return ProgramWord(b, at) << 16 | ProgramWord(b, at + 2);
    }
    uint32_t ActionWord(const Board &b, int character, int action) {
        return ProgramWord(b, ProgramLong(b, kActions + 4u * static_cast<uint32_t>(character)) + 2u * static_cast<uint32_t>(action));
    }
    // How long a frame's record is (the last by the table at 014062)
    uint32_t RecordSize(const Board &b, uint32_t at) {
        const uint8_t flags = ProgramByte(b, at);
        uint32_t size = 6u + ((flags & 4) ? 4u : 0u) + ((flags & 8) ? 4u : 0u);
        const uint32_t does = ProgramWord(b, at + size) & 0x1F, boxes = ProgramWord(b, at + size + 2);
        size += 4 + ((boxes & 0x10) ? 0 : 6 * (boxes & 7)) + ((boxes & 8) ? 2 : 0);
        return size + (does ? ProgramByte(b, 0x014062 + does) : 0);
    }
    // Where a frame of an action is; 0 if there is none
    uint32_t RecordOf(const Board &b, int character, uint32_t frame) {
        const uint32_t word = ActionWord(b, character, static_cast<int>(frame >> 8 & 0xFFFF));
        const uint32_t bank = kBanks + ProgramLong(b, kBanks + 4 * (word >> 12)), number = word & 0xFFF;
        if (number >= ProgramWord(b, bank)) {
            return 0;
        }
        uint32_t at = bank + 2 * ProgramWord(b, bank + 2 * number);
        for (uint32_t n = frame & 0xFF; n; n--) {
            at += RecordSize(b, at);
        }
        return at >= kBanks && at < 0x100000 ? at : 0;
    }
    // The partner's who waits at the edge: drawn for that place alone, dark (palettes 20 to 23) and on a shadow that is
    // part of the picture. The two bosses, who have no partner, have others of theirs under these numbers
    bool PartnersOwn(int character, int action) {
        return character != 10 && character != 12 && ((action >= 112 && action <= 129) || (action >= 132 && action <= 138));
    }
    // (a frame: never 0, a later one of the same action larger. A word 0 is Hayate's first, and in another's table a number
    // not used)
    uint32_t ModelAnimation(const Board &b, int character, int list, int index) {
        const int action = list * 256 + index;
        if (action >= kActionCount || PartnersOwn(character, action) || (character && !ActionWord(b, character, action))) {
            return 0;
        }
        const uint32_t frame = 0x1000000u | static_cast<uint32_t>(action) << 8;
        for (int before = 0; before < action; before++) {
            if (ActionWord(b, character, before) == ActionWord(b, character, action)) {
                return 0;
            }
        }
        return RecordOf(b, character, frame) ? frame : 0;
    }
    int ModelTime(const Board &b, int character, uint32_t frame) {
        const int time = ProgramByte(b, RecordOf(b, character, frame) + 1) & 0x7F;
        return time ? time : 8; // (0: shown for good)
    }
    uint32_t ModelNext(const Board &b, int character, uint32_t frame) {
        const uint32_t at = RecordOf(b, character, frame);
        const uint8_t flags = ProgramByte(b, at);
        if (flags & 2) {
            return frame & ~0xFFu;
        }
        return (flags & 1) || !(ProgramByte(b, at + 1) & 0x7F) || static_cast<int>(frame & 0xFF) + 1 >= kModelFrames ? 0 : frame + 1;
    }
    // How far up an animation's picture is put: 0, or its own height where it is one picture that begins under the ground,
    // off the screen (the lower halves of Kim's phoenix, drawn in the game by an object up in the air). A picture's word is
    // looked up as 013A40 does: its top four bits a bank of them at 200000, its columns and rows in the long found there
    int ModelLift(const Board &b, uint32_t record) {
        const uint8_t flags = ProgramByte(b, record);
        const int up = 2 * static_cast<int8_t>(ProgramByte(b, record + 5)); // (its top, over the ground)
        if ((flags & 0x0C) || !(flags & 3) || up >= 0) {
            return 0;
        }
        const uint32_t word = ProgramWord(b, record + 2), bank = 0x100000 + 4 * (word >> 12);
        const uint32_t at = 0x100000 + (ProgramLong(b, bank) & 0xFFFFFE) + 4 * (word & 0xFFF);
        return at < 0x100000 + (ProgramLong(b, bank + 0x40) & 0xFFFFFE) ? 16 * ((ProgramByte(b, at) & 0xF) + 1) : 0;
    }
    // The frame given as the one shown, to be taken in once more (+0D bit 3), and the stepping kept off (+0E bit 1); what
    // it does as it comes up left out (+0E bit 4)
    void ModelShow(Board &b, int character, uint32_t frame) {
        const uint32_t at = Block(0);
        if (!frame) {
            fight::SetWord(b, at + 0x22, 0xFFFF);
            SetLong(b, at, kStand);
            return;
        }
        const bool drawn = Long(b, at) == kDraw;
        SetLong(b, at, kDraw);
        fight::SetWord(b, at + kHeight, 0);
        const uint32_t record = RecordOf(b, character, frame);
        const uint8_t flags = fight::Byte(b, at + 0x0E);
        if (drawn && Long(b, at + 0x94) == record) {
            if (const int lift = frame & 0xFF ? 0 : ModelLift(b, record)) {
                fight::SetWord(b, at + 0x6C, static_cast<uint16_t>(2 * static_cast<int8_t>(ProgramByte(b, record + 5)) + lift));
            }
            fight::SetByte(b, at + 0x0E, static_cast<uint8_t>((flags & ~1) | 0x12));
            return;
        }
        fight::SetWord(b, at + 0x22, static_cast<uint16_t>(frame >> 8));
        SetLong(b, at + 0x94, record);
        fight::SetByte(b, at + 0x0D, fight::Byte(b, at + 0x0D) | 8);
        fight::SetByte(b, at + 0x0E, static_cast<uint8_t>((flags & ~1) | 0x12));
    }
    // Player 2 and both partners doing nothing, undrawn; player 2 near enough for the picture not to be zoomed out
    void ModelKeep(Board &b, bool shadow) {
        SetLong(b, Block(1), kNothing);
        SetLong(b, Block(1) + kX, Long(b, Block(0) + kX) + (0x10u << 16));
        SetLong(b, Block(1) + kHeight, 0);
        fight::SetWord(b, Block(1) + kBoxes, 0);
        for (uint32_t at = 0x100000; at < 0x108200; at += 0x100) {
            if (Named(b, at + kName, "RELIEFP")) {
                SetLong(b, at, kNothing);
            } else if (Named(b, at + kName, "SHADOW")) {
                const bool wanted = shadow && (fight::Word(b, at + 0xB0) & 0xFFFF) == static_cast<int>(Block(0) & 0xFFFF);
                SetLong(b, at, wanted ? kShadow : kNothing);
            }
        }
    }
    const model::Description &Model() {
        static const model::Description description = [] {
            model::Description m;
            m.characters = {"Hayate", "Eagle", "Gozu", "Mezu", "Rosa", "Kim", "Joker", "Chung", "Gordon", "King Lion", "King Lion, the boss",
                            "Chung, grown", "Jyazu"};
            m.stages = {"Old town, dusk", "Old town, night", "Highway, night", "Highway, day", "Harbour, day", "Harbour, night", "Elevator, sunset",
                        "Elevator, night", "King Lion's hall", "Temple gate"};
            // (what the select screens leave, and the stage last fought on, kept over a challenger's joining: 00DEF6, 00E060)
            m.choose = [](Board &b, int character, int stage) {
                fight::SetByte(b, kFirst, static_cast<uint8_t>(character));
                fight::SetByte(b, 0x10EE5A, static_cast<uint8_t>(stage));
                fight::SetByte(b, 0x10EE5B, static_cast<uint8_t>(stage));
                // (the partners and player 2's are left to the clock, which has no more than a second to go)
                if (Named(b, kSelectClock - 0xB4, "TIMECHK") && fight::Byte(b, kSelectClock) > 1) {
                    fight::SetByte(b, kSelectClock, 1);
                }
            };
            // (the poses before the match over: the clock has begun to go)
            m.ready = [](const Board &b) {
                return Fighting(b) && (fight::Byte(b, kClock) < 0x99 || fight::Word(b, kClockFrames) < fight::Word(b, kSecond60));
            };
            m.begin = [](Board &b) {
                fight::SetWord(b, Block(0) + kX, static_cast<uint16_t>(fight::Word(b, kCameraX) + NeoVideo::kWidth / 2));
                fight::SetByte(b, Block(0) + kFlips, fight::Byte(b, Block(0) + kFlips) & ~2);
            };
            m.keep = ModelKeep;
            m.lists = 2;
            m.animationAt = ModelAnimation;
            m.frameTime = ModelTime;
            m.nextFrame = ModelNext;
            m.showFrame = ModelShow;
            m.kind = [](uint8_t palette) {
                return palette >= 0x10 && palette < 0x40 ? NeoVideo::Parts::Model : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                const uint32_t at = Block(0);
                x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
                y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kHeight) - (fight::Word(b, at + kDepth) >> 1);
            };
            return m;
        }();
        return description;
    }


    // The characters' colours: a set is 24 palettes, everyone's first ones in a row and then the second ones. The two who fight have
    // theirs at 10 and 30, and who waits beside each at A0 and B8; all but two of the grown Chung's are
    // Chung's
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c;
            c.sets = {"First", "Second"};
            c.palette = [](const Board &b, int character, int set, int row, uint16_t out[]) {
                constexpr int kGrown = 11, kChung = 7, kEveryone = 13;
                const int who = character == kGrown && row != 0x10 && row != 0x12 ? kChung : character;
                return colours::InProgram(b, 0x070200 + 32 * static_cast<uint32_t>(24 * (kEveryone * set + who) + row), out);
            };
            c.places = 2;
            c.placeAt = [](int side, int place) { return static_cast<uint8_t>((place ? 0xA0 : 0x10) + side * (place ? 0x18 : 0x20)); };
            c.firstPalette[0] = 0x10;
            c.firstPalette[1] = 0x30;
            c.rows = 0xFFFFFF;
            c.parts = [](const Board &b, int character) { return colours::PartsOf(kizuna::kColourParts, TheColours().rows, b, character); };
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
            // (50 to 8F, and what stands in front of them in 91, 92 and FF; the partners who wait are the fighters' own)
            t.scenery = [](int, uint8_t palette) { return (palette >= 0x50 && palette < 0x90) || palette == 0x91 || palette == 0x92 || palette == 0xFF; };
            t.fighter = [](int, uint8_t palette) { return palette >= 0x10 && palette < 0x40; };
            t.camera = [](const Board &b, guest::Camera &c) { c = {fight::Word(b, kCameraX), 0, 320, std::max<int>(0, fight::Word(b, kCameraY))}; };
            // (the camera goes after the middle of the two, a part of the way a frame)
            t.aim = [](Board &b, int x, int) {
                const int middle = x + 160 + (x - fight::Word(b, kCameraX)) * 6;
                for (int p = 0; p < 2; p++) {
                    fight::SetWord(b, Block(p) + kX, static_cast<uint16_t>(middle + (p ? 30 : -30)));
                }
            };
            t.floor = kBottom - 32; // (they stand 64 towards the back, half of it up the picture)
            t.tunes = {0x21, 0x22, 0x23, 0x24, 0x2B, 0x2C};
            return t;
        }();
        f.stages = &stages;
        // (Start training: How to play, then the team select, on 3328 frames after both players joined, nothing pressed, and lit by these)
        f.selectAfterJoin = 3350;
        f.selecting = Selecting;
        f.selectClock = 0x106FC4;
        f.chosen = TeamChosen;
        // (then the order select, who of the two begins: both sides at once)
        f.laterBegun = [](const Board &b) { return TeamChosen(b, 0) && TeamChosen(b, 1); };
        f.laterChosen = [](const Board &b, int p) { return ((fight::Byte(b, kOrderChosen) >> p) & 1) != 0; };
        f.fighting = Fighting;
        // (a match is a single round: it is over as one of the four fighters is out)
        f.round = [](const Board &) { return 1; };
        f.roundIsMatch = true;
        f.screenX = [](const Board &b, int p) { return fight::Word(b, Block(p) + kX) - fight::Word(b, kCameraX); };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, Block(p) + kHeight) > 0; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, Block(p) + kFlips) & 2) == 0; };
        f.life = [](const Board &b, int p) { return std::max(0, fight::Word(b, Block(p) + kLife)); };
        // (made whole, the partner who waits is too, or a change would bring back what the other took)
        f.setLife = [](Board &b, int p, int life) {
            const uint32_t at = Block(p);
            for (uint32_t one : {kLife, kLifeShown, kLifeSeen}) {
                fight::SetWord(b, at + one, static_cast<uint16_t>(life));
            }
            if (life >= kFull) {
                fight::SetWord(b, at + kPartner, kFull);
                fight::SetWord(b, at + kPartnerShown, kFull);
            }
        };
        f.lifeFull = kFull;
        f.clockValue = [](const Board &b) { return fight::Byte(b, kClock) << 8 | (fight::Word(b, kClockFrames) & 0xFF); };
        // (the second never runs out: its frames set again before they are gone. Over 99 is a clock that stands still)
        f.holdClock = [](Board &b) {
            const int seconds = fight::Byte(b, kClock), frames = fight::Word(b, kClockFrames);
            if (seconds > 0 && seconds <= 0x99) {
                if (seconds < 0x99 && frames > 0) {
                    fight::SetByte(b, kClock, 0x99);
                }
                if (frames > 0 && frames <= 2) {
                    fight::SetWord(b, kClockFrames, static_cast<uint16_t>(fight::Word(b, kSecond60)));
                }
            }
        };
        f.act = ActOf;
        // (a side the computer plays has an object of its own, "AI P1" or "AI P2", that writes the side's controls: it is
        // ended as the game ends an object. The side's other objects (the fighter, the one that reads its controls, "COMND
        // P", its partner and its shadow) are made a person's, the computer's bit of whose they are changed for the
        // person's, and the fighter pointed at the person's controls (its E2) and their history (its E6), which 1088FA and
        // 1088FE have the game turn round by the way the fighter faces. 1088E8 is left as it is: set, the game takes it for
        // a challenger who joins)
        f.givenToPerson = [](Board &b, int p) {
            const int person = 1 << p, computer = 4 << p;
            for (uint32_t at = 0x100000; at < 0x108600; at += 0x100) {
                const int side = fight::Word(b, at + kSide);
                if ((side & 0xF) != computer) {
                    continue;
                }
                if (Named(b, at + kName, "AI P")) {
                    SetLong(b, at, kEndObject);
                } else if (Named(b, at + kName, "FIGHTER") || Named(b, at + kName, "COMND P") || Named(b, at + kName, "RELIEFP") ||
                           Named(b, at + kName, "SHADOW")) {
                    fight::SetWord(b, at + kSide, static_cast<uint16_t>((side & ~0xF) | person));
                    if (at == Block(p)) {
                        SetLong(b, at + kControls, 0x108956u + 8u * static_cast<uint32_t>(p));
                        SetLong(b, at + kHistory, 0x108988u + 0x42u * static_cast<uint32_t>(p));
                        SetLong(b, kPeoplesBlocks + 4u * static_cast<uint32_t>(p), at);
                    }
                }
            }
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::Throwable |
                     1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack;
        // (the picture zooms out as the fighters part: a place's distance from 10966E and 109670 shrunk (015004, 0150CC))
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            const int across = fight::Byte(b, kZoom), down = fight::Byte(b, kZoom + 2);
            if (across == 0xFF && down == 0xFF) {
                return false;
            }
            z.scale = static_cast<float>(across + 1) / 256.0f;
            z.scaleY = static_cast<float>(down + 1) / 256.0f;
            z.x = static_cast<float>(fight::Word(b, kZoomX) - fight::Word(b, kCameraX));
            z.y = static_cast<float>(kBottom + fight::Word(b, kCameraY) - fight::Word(b, kZoomY));
            return true;
        };
        // (the game's one box test, after every object has run)
        // The skyline, buildings and floor have independent scroll
        // rates. Their tile lists remain resident as the fighters zoom.
        f.stageColumns = [](Board &b) {
            auto &video = b.video;
            const auto &v = video.s.vram;
            std::fill_n(video.sceneOffset, 381, 0);
            video.shiftedScene = false;
            const int zoom = fight::Byte(b, kZoom) + 1;
            const int origin = -fight::Word(b, 0x109672) * zoom / 256;
            if (640 * zoom / 256 >= NeoVideo::kWideWidth) {
                video.viewLeft = std::clamp(-NeoVideo::kMargin, origin, origin + 640 * zoom / 256 - NeoVideo::kWideWidth);
            }
            auto plane = [&](int first, int count, bool round) {
                for (int n = first; n < first + count; ++n) {
                    const int pos = v[0x8200 + n], rows = pos & 63;
                    if (!rows || (pos & 64)) {
                        continue;
                    }
                    const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
                    const int scale = (v[0x8000 + n] & 255) + 1;
                    const int left = x - (n - first) * scale / 16;
                    const int span = count * scale / 16;
                    const int start = round || span < NeoVideo::kWideWidth ? left :
                        std::clamp(left, video.viewLeft + NeoVideo::kWideWidth - span, video.viewLeft);
                    video.sceneOffset[n] = start - left;
                    video.shiftedScene |= start != left;
                    video.layers.push_back({first, count, start, (512 - (pos >> 7)) & 511, rows, scale, scale - 1});
                    if (round) {
                        for (int x2 : {start - span, start + span}) {
                            video.layers.push_back({first, count, x2, (512 - (pos >> 7)) & 511, rows, scale, scale - 1, true});
                        }
                    }
                    break;
                }
            };
            // (the stage's pieces, as the game's drawing of them goes through them (016BF2): 109688 how many, then where each
            // is; in one, +5E its first sprite, +54 its columns but one, and bit 1 of +53 where it goes round the screen)
            const int pieces = std::clamp(fight::Word(b, 0x109688), 0, 16);
            for (int i = 0; i < pieces; ++i) {
                const uint32_t at = 0x100000u | (fight::Word(b, 0x10968A + 2u * static_cast<uint32_t>(i)) & 0xFFFF);
                const int first = fight::Word(b, at + 0x5E) + 1, count = fight::Byte(b, at + 0x54) + 1;
                if (first >= 1 && first + count <= 381) {
                    plane(first, count, (fight::Byte(b, at + 0x53) & 2) != 0);
                }
            }
            std::sort(video.layers.begin(), video.layers.end(), [](const auto &one, const auto &other) { return one.first < other.first; });
        };
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x02B7AC, "wide left wall", [](M68K &c) {
                    const auto &b = static_cast<Board &>(c.bus);
                    if (fight::WideArena(b)) {
                        const int margin = NeoVideo::kMargin * 256 / (fight::Byte(b, kZoom) + 1);
                        c.d[1] -= std::clamp(static_cast<int>(c.d[1]), 0, margin);
                    }
                    return false;
                });
                AddHook(0x02B7E2, "wide right wall", [](M68K &c) {
                    const auto &b = static_cast<Board &>(c.bus);
                    if (fight::WideArena(b)) {
                        const int margin = NeoVideo::kMargin * 256 / (fight::Byte(b, kZoom) + 1);
                        c.d[1] += std::clamp(fight::Word(b, 0x10967C) - static_cast<int>(c.d[1]), 0, margin);
                    }
                    return false;
                });
                AddHook(0x0208E4, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x2E6C, 0x20, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D | 1u << 0x1E;
        g.soundtrack.twoParamCmds = 1u << 0x14 | 1u << 0x15; // (a bank's command and its voice, both)
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
