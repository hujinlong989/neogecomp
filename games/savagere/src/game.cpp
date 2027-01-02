// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Savage Reign: its facts for the training mode (runtime/fight.h).
//
// Kizuna Encounter (games/kizuna) came after it and is built the same way; each address here was found in Savage Reign's own
// 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
// The game's work RAM base (its a5) is 108000. Its objects are blocks of 100 bytes from 100000: a block's first long is its
// routine and the 8 bytes at +10 its name ("FIGHTER ", "SEL CUR1"; the first byte 0: the block is free). What it keeps:
//   108110           what the game is doing: "GAME" a fight, "SELECT" the select screens (How to play with them)
//   108466, 108467   each side a person's (FF), else the computer's; 1081C0, 1081C1 the same as the game last saw them
//   10846A, 10846E   the fighters' blocks (a long each)
//   108490, 108491   the rounds each has won; 1084AA the rounds fought before this one
//   1084A8           the clock: its seconds (BCD), then the frames left of the second
//   10966A, 10966E   the camera: the screen's left edge and how far it has risen; 109672, 109674 the zoom across and down
//                    (FF full size); 109676, 109678 the place in the stage the zoom is about
//   109666           which things make an object's boxes smaller: bit 0B of its block's bit 3 its depth, bit 4 the zoom undone
//   10AFEE, 10AFF0   the objects whose boxes are to be tested this frame: how many, and the low word of each
// In a block:
//   0A bit 0 it meets nothing; 0B bit 2 facing left; 20 x, 24 how far towards the back of the stage, 28 its height; 2C, 2E its
//   size across and up (FF full); 36 whose it is (1 and 2 a person's side 1 and 2, 4 and 8 a computer's; more bits for what
//   is no fighter);
//   3A, 3B  what it is doing: 00 standing, walking (01), crouching (02), jumping (03 to 05), guarding (06), hit, an attack
//           from 30, a guard hit (36); 3A 80 in the second part of an attack
//   57  how many boxes, and from 58 the boxes, 6 bytes each: the type (bit 7: it has met something), the strength, left,
//       right, bottom and top from the object's place in steps of 4 pixels, signed, across as for one facing right;
//   93 bit 1 an attack, 2 guarding, 3 hit, 5 crouching, 6 in the air;
//   94  life (F0 full); 9A what is left of its being dazed; A6 not negative: nothing hits it yet
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/edges_wide.h"
#include "../../../runtime/model.h"
#include "../../../runtime/native68k.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace neogecomp {

namespace {
    constexpr uint32_t kUserMode = 0x10FDAF, kTask = 0x108110, kPersons = 0x108466, kPersonsSeen = 0x1081C0, kBlocks = 0x10846A;
    constexpr uint32_t kWins = 0x108490, kClock = 0x1084A8, kRoundsBefore = 0x1084AA;
    constexpr uint32_t kShrinks = 0x109666, kCameraX = 0x10966A, kCameraY = 0x10966E, kZoom = 0x109672, kZoomX = 0x109676, kZoomY = 0x109678;
    constexpr uint32_t kTestedCount = 0x10AFEE, kTestedList = 0x10AFF0;
    // In a block
    constexpr uint32_t kGone = 0x0A, kFlips = 0x0B, kStarted = 0x0C, kName = 0x10, kX = 0x20, kDepth = 0x24, kHeight = 0x28, kSizeX = 0x2C, kSizeY = 0x2E;
    constexpr uint32_t kSide = 0x36, kDoing = 0x3A, kBoxCount = 0x57, kBoxes = 0x58, kStateIs = 0x93, kLife = 0x94, kSafe = 0xA6;
    constexpr int kFull = 0xF0, kFront = 0x30;
    // The routine that ends an object, and the one that tests the boxes
    constexpr uint32_t kEndObject = 0x01DF62, kBoxTest = 0x02070E;
    // The line of the picture the stage's height 0 is on
    constexpr int kBottom = 240;

    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    uint32_t Block(const Board &b, int player) {
        return Long(b, kBlocks + 4u * static_cast<uint32_t>(player));
    }
    bool Named(const Board &b, uint32_t at, const char *name) {
        return std::memcmp(&b.ram[at & 0xFFFF], name, std::strlen(name)) == 0;
    }
    bool IsFighter(const Board &b, uint32_t at) {
        return at >= 0x100000 && at < 0x108000 && !(at & 0xFF) && Named(b, at + kName, "FIGHTER ");
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && Named(b, kTask, "GAME") && IsFighter(b, Block(b, 0)) && IsFighter(b, Block(b, 1)) &&
               fight::GameRunning(b, Block(b, 0));
    }
    // (the select screen's two cursors: 6 as they are moved, 7 once pressed)
    uint32_t Cursor(const Board &b, int p) {
        for (uint32_t at = 0x100000; at < 0x108000; at += 0x100) {
            if (Named(b, at + kName, p ? "SEL CUR2" : "SEL CUR1")) {
                return at;
            }
        }
        return 0;
    }
    bool Selecting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && Named(b, kTask, "SELECT") && Cursor(b, 0);
    }
    bool Chosen(const Board &b, int p) {
        const uint32_t cursor = Cursor(b, p);
        return cursor && fight::Byte(b, cursor + kStarted) == 7;
    }

    fight::Act ActOf(const Board &b, int p) {
        const uint32_t at = Block(b, p);
        const int doing = fight::Word(b, at + kDoing) & 0xFFFF;
        const uint8_t is = fight::Byte(b, at + kStateIs);
        // (hit, falling, lying down and getting up)
        if ((is & 0x08) || (doing >= 0x07 && doing < 0x30) || doing == 0x50) {
            return fight::Act::Hit;
        }
        if (doing == 0x36) {
            return fight::Act::Guard;
        }
        return doing < 0x07 && !(is & 0x02) ? fight::Act::Free : fight::Act::Busy;
    }

    // The boxes the game tests this frame, as its own test (02070E) takes them: each object of its list against each other
    // one of the other side, no further apart than 8 in depth. An attack (types 10 and up) meets a body's types but 3; two
    // bodies push each other away
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        const int count = std::min(fight::Word(b, kTestedCount) & 0xFFFF, 128);
        // (the list is emptied as it is tested: after the frame, the fighters alone)
        const int total = count ? count : 2;
        for (int n = 0; n < total; n++) {
            const uint32_t at = count ? 0x100000u + static_cast<uint32_t>(fight::Word(b, kTestedList + 2u * static_cast<uint32_t>(n)) & 0xFFFF) : Block(b, n);
            const int boxes = fight::Byte(b, at + kBoxCount);
            if (at >= 0x108000 || !boxes || boxes > 8 || fight::Byte(b, at + kName) == 0) {
                continue;
            }
            const int side = fight::Word(b, at + kSide) & 0xF;
            const int owner = (side & 5) ? 0 : 1;
            const bool fighter = at == Block(b, owner);
            const int depth = fight::Word(b, at + kDepth);
            if (!fighter && std::abs(depth - fight::Word(b, Block(b, 1 - owner) + kDepth)) >= 8) {
                continue;
            }
            // (its size, 0207E4)
            const uint8_t flags = fight::Byte(b, at + kFlips), shrinks = fight::Byte(b, kShrinks);
            int sizeX = fight::Byte(b, at + kSizeX), sizeY = fight::Byte(b, at + kSizeY);
            if (shrinks) {
                const int by = 0x100 - (std::max(0, depth - kFront) >> 1);
                if ((flags & 8) && by < 0x100 && by > 0) {
                    sizeX = sizeX * by >> 8, sizeY = sizeY * by >> 8;
                }
                if (flags & 0x10) {
                    sizeX = (sizeX << 8) / (fight::Byte(b, kZoom) + 1), sizeY = (sizeY << 8) / (fight::Byte(b, kZoom + 2) + 1);
                }
            }
            sizeX++, sizeY++;
            const int x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
            const int y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kHeight) - (depth >> 1);
            for (int i = 0; i < boxes; i++) {
                const uint32_t one = at + kBoxes + 6u * static_cast<uint32_t>(i);
                const uint8_t type = fight::Byte(b, one);
                auto part = [&](uint32_t k, int size) { return (static_cast<int8_t>(fight::Byte(b, one + k)) * 4 * size) >> 8; };
                int x0 = part(2, sizeX), x1 = part(3, sizeX);
                const int y0 = part(4, sizeY), y1 = part(5, sizeY);
                if (flags & 4) {
                    const int t = x0;
                    x0 = -x1, x1 = -t;
                }
                auto add = [&](HitBox::Kind kind) {
                    if (x1 <= x0 || y1 <= y0) {
                        return;
                    }
                    HitBox box{static_cast<float>(x + x0), static_cast<float>(y - y1), static_cast<float>(x + x1 + 1), static_cast<float>(y - y0 + 1), kind};
                    box.owner = static_cast<uint8_t>(owner);
                    out.push_back(box);
                };
                // (an attack that has met something is tested no more)
                if (type & 0x80) {
                    continue;
                }
                const bool gone = fight::Byte(b, at + kGone) & 1;
                if (type >= 0x10) {
                    if (!gone) {
                        add(fighter ? HitBox::Attack : HitBox::ShotAttack);
                    }
                    continue;
                }
                if (fighter && i == 0) {
                    add(HitBox::Push);
                }
                if (type == 3 || gone || !(fight::Byte(b, at + kSafe) & 0x80)) {
                    continue;
                }
                add(fighter ? HitBox::Hurt : HitBox::ShotHurt);
            }
        }
    }

    // --- the model viewer (runtime/model.h) ---
    // An animation is begun by its number (+3C, and bit 5 of +0B) and stepped at 01E500, as the block is drawn by the routine
    // after it (01EB5A, both). The character's table of words (05F9CE, by +38) gives a number in the list at 200000, or from
    // 1000 on in the one at 280000: where the frames are. A word with its top bit set is a place in the words at 061E0E:
    // there the number is, and those of one or two things more drawn with it, a block each ("PILE ACT", whose +B0 is the
    // fighter's). A frame (01E7D8): its flags (20 the last, 40 gone round from), its time (0 for good), the picture, two
    // bytes for its place, how many boxes and these, 6 bytes each. +41 is which frame it is, +44 where the next one is
    constexpr uint32_t kActions = 0x05F9CE, kComposites = 0x061E0E;
    constexpr uint32_t kStand = 0x03C29C, kDraw = 0x01EB5A, kNothing = 0x01EB2A, kShadow = 0x02FA78; // (routines: standing begun; stepped and drawn, no more; an `rts`; a fighter's shadow)
    constexpr int kModelFrames = 0x80, kActionCount = 0x160;
    constexpr int kEffects = 312; // (from here to 351 every character's table has the same: flames, dust, sparks, nobody in them)
    constexpr uint32_t kAction = 0x3C, kFrameTime = 0x40, kFrameNumber = 0x41, kFrameSpent = 0x42, kNextRecord = 0x44, kFrameFlags = 0x4A, kOwner = 0xB0;

    void SetLong(Board &b, uint32_t address, uint32_t value) {
        fight::SetWord(b, address, static_cast<uint16_t>(value >> 16));
        fight::SetWord(b, address + 2, static_cast<uint16_t>(value));
    }
    // (the program as the 68000 sees it: its first MB at 000000, its second at 200000)
    uint8_t ProgramByte(const Board &b, uint32_t address) {
        if (address >= 0x200000) {
            address -= 0x100000;
        }
        return address < b.program.size() ? b.program[address] : 0;
    }
    uint32_t ProgramWord(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(ProgramByte(b, at)) << 8 | ProgramByte(b, at + 1);
    }
    uint32_t ProgramLong(const Board &b, uint32_t at) {
        return ProgramWord(b, at) << 16 | ProgramWord(b, at + 2);
    }
    uint32_t ActionWord(const Board &b, int character, int action) {
        return ProgramWord(b, ProgramLong(b, kActions + 4u * static_cast<uint32_t>(character)) + 2u * static_cast<uint32_t>(action));
    }
    // The frames numbered so; 0 if there are none
    uint32_t FramesOf(const Board &b, uint32_t number) {
        const bool second = number >= 0x1000;
        const uint32_t from = ProgramLong(b, (second ? 0x280000 : 0x200000) + 4 * (number & 0xFFF));
        if (from & 0x80000001) {
            return 0;
        }
        const uint32_t at = from + (second ? 0x281D7C : 0x202E24);
        return at < (second ? 0x2A0EAFu : 0x22B3C3u) ? at : 0;
    }
    uint32_t RecordAt(const Board &b, uint32_t frames, uint32_t number) {
        for (; number && frames; number--) {
            frames += 8 + 6 * ProgramByte(b, frames + 7);
        }
        return frames;
    }
    uint32_t RecordOf(const Board &b, int character, uint32_t frame) {
        uint32_t word = ActionWord(b, character, static_cast<int>(frame >> 8 & 0xFFFF));
        if (word & 0x8000) {
            word = ProgramWord(b, kComposites + 2 * (word & 0x3FFF));
        }
        return RecordAt(b, FramesOf(b, word), frame & 0xFF);
    }
    // Whose a picture is, by its number: each fighter's are 200 numbers or more together, those of two built alike in one (by
    // the first of them). -1: an effect, anybody's
    int OwnerOf(uint32_t picture) {
        constexpr int8_t kOwners[] = {0, 1, 2, 2, 4, 5, 6, 8, 7, 7, 9};
        if ((picture >= 0x0DC0 && picture < 0x0E00) || (picture >= 0x1600 && picture < 0x17E0) || picture >= 0x1800) {
            return -1;
        }
        return picture >= 0x1400 ? 9 : kOwners[picture >> 9];
    }
    // (another fighter's pictures would be in the wrong colours: a number not used has a 0, Hayate's first, and the tables of
    // Joker, Chung, Gordon and the grown Chung have others' from 206 to 221)
    bool AnothersPictures(const Board &b, int character, uint32_t frame) {
        constexpr int8_t kLike[] = {0, 1, 2, 2, 4, 5, 6, 7, 8, 9, 9, 7};
        const int owner = OwnerOf(ProgramWord(b, RecordOf(b, character, frame) + 2));
        return owner >= 0 && owner != kLike[character];
    }
    // (a frame: never 0, a later one of the same action larger)
    uint32_t ModelAnimation(const Board &b, int character, int list, int index) {
        const int action = list * 256 + index;
        if (action >= kActionCount) {
            return 0;
        }
        const uint32_t frame = 0x1000000u | static_cast<uint32_t>(action) << 8;
        for (int before = 0; before < action; before++) {
            if (ActionWord(b, character, before) == ActionWord(b, character, action)) {
                return 0;
            }
        }
        return RecordOf(b, character, frame) && (action >= kEffects || !AnothersPictures(b, character, frame)) ? frame : 0;
    }
    int ModelTime(const Board &b, int character, uint32_t frame) {
        const int time = ProgramByte(b, RecordOf(b, character, frame) + 1);
        return time ? time : 8;
    }
    uint32_t ModelNext(const Board &b, int character, uint32_t frame) {
        const uint32_t at = RecordOf(b, character, frame);
        const uint8_t flags = ProgramByte(b, at);
        if (!ProgramByte(b, at + 1) || (flags & 0x20) || static_cast<int>(frame & 0xFF) + 1 >= kModelFrames) {
            return 0;
        }
        return (flags & 0x40) ? frame & ~0xFFu : frame + 1;
    }
    // A block's frame `number` of those at `frames` given as the one to come, its time up; once it is in, held (+0B bit 6)
    void HoldFrame(Board &b, uint32_t at, uint32_t frames, uint32_t number) {
        const uint32_t record = RecordAt(b, frames, number);
        const uint8_t flags = fight::Byte(b, at + kFlips);
        if (Long(b, at) == kDraw && Long(b, at + kNextRecord) == RecordAt(b, record, 1) && fight::Byte(b, at + kFrameNumber) == number) {
            fight::SetByte(b, at + kFlips, (flags & ~0x20) | 0x40);
            return;
        }
        SetLong(b, at, kDraw);
        fight::SetByte(b, at + kFlips, flags & ~0x60);
        fight::SetByte(b, at + kFrameTime, 0);
        fight::SetByte(b, at + kFrameNumber, static_cast<uint8_t>(number - 1));
        fight::SetWord(b, at + kFrameSpent, 0);
        fight::SetByte(b, at + kFrameFlags, 0);
        SetLong(b, at + kNextRecord, record);
    }
    // (every block of a name that is one fighter's)
    template <class Do> void EachPiece(const Board &b, const char *name, uint32_t fighter, Do &&act) {
        for (uint32_t at = 0x100000; at < 0x108000; at += 0x100) {
            if (Named(b, at + kName, name) && (fight::Word(b, at + kOwner) & 0xFFFF) == static_cast<int>(fighter & 0xFFFF)) {
                act(at);
            }
        }
    }
    // Whether what is shown is one of those effects. A fighter's shadow is in palette 21, which some of them are in too: they
    // are shown without one
    bool g_effectShown = false;
    void ModelShow(Board &b, int character, uint32_t frame) {
        const int action = static_cast<int>(frame >> 8 & 0xFFFF);
        g_effectShown = frame && action >= kEffects;
        if (g_effectShown) {
            EachPiece(b, "SHADOW ", Block(b, 0), [&](uint32_t at) { SetLong(b, at, kNothing); });
        }
        const uint32_t at = Block(b, 0);
        const bool same = frame && Long(b, at) == kDraw && fight::Word(b, at + kAction) == action;
        if (!same) {
            EachPiece(b, "PILE ACT", at, [&](uint32_t piece) { SetLong(b, piece, kEndObject); });
        }
        if (!frame) {
            SetLong(b, at, kStand);
            return;
        }
        fight::SetWord(b, at + kHeight, 0);
        if (!same) {
            // (begun by the game, which makes the blocks of what is drawn with it)
            SetLong(b, at, kDraw);
            fight::SetWord(b, at + kAction, static_cast<uint16_t>(action));
            fight::SetByte(b, at + kFlips, (fight::Byte(b, at + kFlips) & ~0x40) | 0x20);
            return;
        }
        HoldFrame(b, at, RecordOf(b, character, frame & ~0xFFu), frame & 0xFF);
        EachPiece(b, "PILE ACT", at, [&](uint32_t piece) {
            // (the piece may have fewer frames, or go round sooner)
            const uint32_t frames = FramesOf(b, static_cast<uint32_t>(fight::Word(b, piece + 0x3E) & 0xFFFF));
            uint32_t number = 0;
            for (uint32_t n = 0; n < (frame & 0xFF); n++) {
                const uint32_t record = RecordAt(b, frames, number);
                const uint8_t flags = ProgramByte(b, record);
                number = (flags & 0x20) || !ProgramByte(b, record + 1) ? number : (flags & 0x40) ? 0 : number + 1;
            }
            HoldFrame(b, piece, frames, number);
            fight::SetByte(b, piece + kFlips, (fight::Byte(b, piece + kFlips) & ~4) | (fight::Byte(b, at + kFlips) & 4));
            for (uint32_t n = kX; n < kSizeY + 2; n += 2) {
                fight::SetWord(b, piece + n, static_cast<uint16_t>(fight::Word(b, at + n)));
            }
        });
    }
    // Player 2 and what is drawn with him doing nothing, undrawn, near enough for the picture not to be zoomed out
    void ModelKeep(Board &b, bool shadow) {
        const uint32_t one = Block(b, 0), two = Block(b, 1);
        SetLong(b, two, kNothing);
        SetLong(b, two + kX, Long(b, one + kX) + (0x10u << 16));
        SetLong(b, two + kHeight, 0);
        fight::SetByte(b, two + kBoxCount, 0);
        EachPiece(b, "PILE ACT", two, [&](uint32_t at) { SetLong(b, at, kNothing); });
        EachPiece(b, "SHADOW ", two, [&](uint32_t at) { SetLong(b, at, kNothing); });
        EachPiece(b, "SHADOW ", one, [&](uint32_t at) { SetLong(b, at, shadow ? kShadow : kNothing); });
        // (the lake's fish, who come after a while to bite whoever stands there, stay under: 0557E0 has them come)
        for (uint32_t at = 0x100000; at < 0x108000; at += 0x100) {
            if (Long(b, at) == 0x0557E0) {
                SetLong(b, at, kNothing);
            }
        }
    }
    const model::Description &Model() {
        static const model::Description description = [] {
            model::Description m;
            m.characters = {"Hayate", "Eagle", "Gozu", "Mezu", "Carol", "Nicola", "Joker", "Chung", "Gordon", "King Lion", "King Lion, the boss",
                            "Chung, grown"};
// (11 to 13 are the first again with what is to be broken in it, seen smaller)
            m.stages = {"Temple", "Wrestling ring", "Lava cave", "Icy lake", "Amusement park", "Submarine dock", "Slums", "Market street", "Police chase",
                        "King Lion's hall", "King Lion's hall, in ruins"};
            // (what the select screens leave with their own block, which the match is made from as they end: 006A0C)
            m.choose = [](Board &b, int character, int stage) {
                for (uint32_t at = 0x100000; at < 0x108000; at += 0x100) {
                    if (Named(b, at + kName, "SEL DIR ") && Named(b, kTask, "SELECT")) {
                        fight::SetByte(b, at + 0xD5, static_cast<uint8_t>(stage));
                        fight::SetByte(b, at + 0xD6, static_cast<uint8_t>(character));
                    }
                }
            };
            m.ready = [](const Board &b) { return Fighting(b) && fight::Word(b, kClock) != 0x603C; };
            m.begin = [](Board &b) {
                const uint32_t at = Block(b, 0);
                fight::SetWord(b, at + kX, static_cast<uint16_t>(fight::Word(b, kCameraX) + NeoVideo::kWidth / 2));
                fight::SetByte(b, at + kFlips, fight::Byte(b, at + kFlips) & ~4);
            };
            m.keep = ModelKeep;
            m.lists = 2;
            m.animationAt = ModelAnimation;
            m.frameTime = ModelTime;
            m.nextFrame = ModelNext;
            m.showFrame = ModelShow;
            m.kind = [](uint8_t palette) {
                return palette >= 0x10 && palette < 0x40 && (palette != 0x21 || g_effectShown) ? NeoVideo::Parts::Model : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                const uint32_t at = Block(b, 0);
                x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
                y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kHeight) - (fight::Word(b, at + kDepth) >> 1);
            };
            return m;
        }();
        return description;
    }


    // The characters' colours: a set is 16 palettes, a character's two one after the other. Player 1's go to 10 on and player 2's to
    // 30 on, which the game changes two of all the time; the grown Chung's are Chung's
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c;
            c.sets = {"A", "B"};
            c.palette = [](const Board &b, int character, int set, int row, uint16_t out[]) {
                constexpr int kBoss = 10, kGrown = 11, kChung = 7;
                const int who = character == kGrown ? kChung : character;
                const uint32_t first = who == kBoss ? 0x1AAC00 : 0x1A4000 + 0x400 * static_cast<uint32_t>(who);
                return colours::InProgram(b, first + 32 * static_cast<uint32_t>(16 * set + row), out);
            };
            c.firstPalette[0] = 0x10;
            c.firstPalette[1] = 0x30;
            c.rows = 0xFFF3;
            c.parts = [](const Board &b, int character) { return colours::PartsOf(savagere::kColourParts, TheColours().rows, b, character); };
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
            // (from 50 on; the fighters' are 10 to 3F, their shadows' 21)
            t.scenery = [](int, uint8_t palette) { return palette >= 0x50 && palette < 0x90; };
            t.fighter = [](int, uint8_t palette) { return palette >= 0x10 && palette < 0x40; };
            t.camera = [](const Board &b, guest::Camera &c) { c = {fight::Word(b, kCameraX), 0, 320, std::max<int>(0, fight::Word(b, kCameraY))}; };
            // (the camera is at the middle of the two and an eighth as far again from the stage's middle: 0203B6)
            t.aim = [](Board &b, int x, int) {
                const int middle = 320 + (x - 160) * 8 / 9;
                for (int p = 0; p < 2; p++) {
                    fight::SetWord(b, Block(b, p) + kX, static_cast<uint16_t>(middle + (p ? 30 : -30)));
                }
            };
            t.floor = kBottom - 24; // (they stand 48 towards the back, half of it up the picture)
            t.tunes = {0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B};
            return t;
        }();
        f.stages = &stages;
        f.selectAfterJoin = 2480;
        f.selecting = Selecting;
        f.selectClock = 0x102CC4;
        f.chosen = Chosen;
        f.fighting = Fighting;
        f.round = [](const Board &b) { return fight::Byte(b, kRoundsBefore) + 1; };
        f.screenX = [](const Board &b, int p) { return fight::Word(b, Block(b, p) + kX) - fight::Word(b, kCameraX); };
        f.airborne = [](const Board &b, int p) { return (fight::Byte(b, Block(b, p) + kStateIs) & 0x40) != 0; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, Block(b, p) + kFlips) & 4) == 0; };
        // (the fighters' blocks are gone as soon as a round is over: who has won more says who won the match)
        f.life = [](const Board &b, int p) {
            if (!IsFighter(b, Block(b, p))) {
                return fight::Byte(b, kWins + static_cast<uint32_t>(p)) > fight::Byte(b, kWins + static_cast<uint32_t>(1 - p)) ? kFull : 0;
            }
            return std::max(0, fight::Word(b, Block(b, p) + kLife));
        };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, Block(b, p) + kLife, static_cast<uint16_t>(life)); };
        f.lifeFull = kFull;
        f.clockValue = [](const Board &b) { return fight::Word(b, kClock) & 0xFFFF; };
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kClock) > 0 && fight::Byte(b, kClock) < 0x60) {
                fight::SetByte(b, kClock, 0x60);
            }
        };
        f.act = ActOf;
        // (a side the computer plays has two objects of its own, "ENE COM " and "ENE CONT", that write the side's controls:
        // they are ended as the game ends an object, the side's others are made a person's, and so is the side)
        f.givenToPerson = [](Board &b, int p) {
            const int person = 1 << p, computer = 4 << p;
            for (uint32_t at = 0x100000; at < 0x108000; at += 0x100) {
                const int side = fight::Word(b, at + kSide);
                if ((side & 0xF) != computer) {
                    continue;
                }
                if (Named(b, at + kName, "ENE CO")) {
                    fight::SetWord(b, at, static_cast<uint16_t>(kEndObject >> 16));
                    fight::SetWord(b, at + 2, static_cast<uint16_t>(kEndObject & 0xFFFF));
                } else if (Named(b, at + kName, "FIGHTER ") || Named(b, at + kName, "COMMAND ") || Named(b, at + kName, "SHADOW ")) {
                    fight::SetWord(b, at + kSide, static_cast<uint16_t>((side & ~0xF) | person));
                }
            }
            // (as last seen too, or the game takes it for a challenger who joins)
            fight::SetByte(b, kPersons + static_cast<uint32_t>(p), 0xFF);
            fight::SetByte(b, kPersonsSeen + static_cast<uint32_t>(p), 0xFF);
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack;
        // (the picture zooms out as the fighters part: a place's distance from 109676 and 109678 shrunk)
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
        f.strip = {1, 40};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x01FCC6, "wide edges", fight::WideEdges<0x109772, 0x109774, kZoom, 640>);
                AddHook(kBoxTest, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x792E, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D |
                                 1u << 0x1E;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
