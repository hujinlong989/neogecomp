// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Voltage Fighter Gowcaizer: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
//   102CD4, 10358A   the fighters, 8B6 bytes each; the first 80 bytes are the fighter, then five more objects of 80 each
//                    (what is thrown):
//     +00            FF nobody
//     +04            what it is doing: 0 stands, 1 and 2 walks, 3 and 5 guards, 4 crouches, 6 jumps
//     +0C, +0E       up from the ground and across the stage (words from 8000; 16 to a pixel)
//     +22            bit 1: facing left
//     +23            bit 0: its attack has hit; bit 7: it has been hit
//     +24            bits 0 and 1: an attack (an object: 1 tested against the fighter, 2 against objects too);
//                    bit 6 of a fighter: free to act, of an object: hits nothing
//     +25            bit 0: half the size
//     +26, +2A       its picture (24 bits) and how far into its list
//     +34            its life (a word, 64 full, below 0 once beaten)
//     +36, +3A       its attack and push boxes, and where it can be hit
//     +66            0 the fighter, else which of its objects
//     +8B4           bit 7: the whole side half the size
//   103160, 103A16   bit 0: the computer plays this side
//   1000A2, 1000A3   2 once player 1 and player 2 has chosen
//   1026C4           the zoom (a word, 100 is full size)
//   1026DA           bit 1: the round is on, bit 0: it is decided
//   101EB2           rounds fought in the match before this one (a word)
//   1062E0, 1062E1   the round's clock: a count of frames, then the seconds
//   103F8E, 103F90   the middle of the picture across, and how far up it is (words from 8000; 64 to a pixel)
// A picture's boxes (numbers into those lists, 0 none): +08 pushes, +09 and +0A where it can be hit, +0B and +0E its
// attack, which counts while +0C is set. A box is eight bytes: width, how far ahead, height, how far down (16 to a pixel).
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x102CD4, kSideSize = 0x8B6, kObjectSize = 0x80, kObjects = 6;
    constexpr uint32_t kPlays = 0x103160, kChosen = 0x1000A2, kZoom = 0x1026C4, kRoundOn = 0x1026DA, kRoundsBefore = 0x101EB2;
    constexpr uint32_t kSeconds = 0x1062E1, kCameraX = 0x103F8E, kCameraY = 0x103F90, kUserMode = 0x10FDAF, kPlayerIn = 0x10FDB6;
    // In an object's block
    constexpr uint32_t kDoing = 0x04, kY = 0x0C, kX = 0x0E, kFacing = 0x22, kHit = 0x23, kAttacks = 0x24, kSmall = 0x25;
    constexpr uint32_t kPicture = 0x26, kInList = 0x2A, kLife = 0x34, kAttackBoxes = 0x36, kHurtBoxes = 0x3A, kSideSmall = 0x8B4;
    // The program's routine that tests the boxes
    constexpr uint32_t kBoxTest = 0x013A66;
    constexpr int kLifeFull = 0x64, kZero = 0x8000, kGroundOnScreen = 208, kMiddle = 160, kRoundSeconds = 60;

    uint32_t At(int player) {
        return kFighters + kSideSize * static_cast<uint32_t>(player);
    }
    uint8_t Rom(const Board &b, uint32_t address) {
        if (address >= 0x200000 && address < 0x300000) {
            address += b.l.bankBase - 0x200000; // (the second megabyte)
        }
        return address < b.program.size() ? b.program[address] : 0;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }
    int UWord(const Board &b, uint32_t address) {
        return fight::Word(b, address) & 0xFFFF;
    }
    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(UWord(b, address)) << 16 | static_cast<uint32_t>(UWord(b, address + 2));
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && (fight::Byte(b, kRoundOn) & 3) == 2 && fight::GameRunning(b, At(0));
    }

    // Where a place on the stage is in the picture before the zoom
    float ScreenX(const Board &b, float x) {
        return x / 16.0f - static_cast<float>(UWord(b, kCameraX) - kZero) / 64.0f + kMiddle;
    }
    float ScreenY(const Board &b, float down) {
        return kGroundOnScreen + down / 16.0f + static_cast<float>(UWord(b, kCameraY) - kZero) / 64.0f;
    }
    float Scale(const Board &b) {
        return static_cast<float>(UWord(b, kZoom)) / 256.0f;
    }

    // (as 13BB6 and 13FB8 place them)
    void Add(std::vector<HitBox> &out, const Board &b, int side, uint32_t at, uint32_t list, int number, HitBox::Kind kind) {
        if (!number) {
            return;
        }
        const uint32_t box = (Long(b, at + list) & 0xFFFFFF) + 8 * static_cast<uint32_t>(number - 1);
        float size = fight::Byte(b, at + kSmall) & 1 ? 0.5f : 1.0f;
        if (fight::Byte(b, At(side) + kSideSmall) & 0x80) {
            size *= 0.5f;
        }
        const float wide = static_cast<float>(RomWord(b, box)) * size, high = static_cast<float>(RomWord(b, box + 4)) * size;
        float across = static_cast<float>(RomWord(b, box + 2)) * size;
        if (fight::Byte(b, at + kFacing) & 2) {
            across = -(across + wide);
        }
        const float left = across + static_cast<float>(UWord(b, at + kX) - kZero);
        const float top = static_cast<float>(RomWord(b, box + 6)) * size - static_cast<float>(UWord(b, at + kY) - kZero);
        HitBox found{ScreenX(b, left), ScreenY(b, top), ScreenX(b, left + wide), ScreenY(b, top + high), kind};
        found.owner = static_cast<uint8_t>(side);
        out.push_back(found);
    }
    // (as 13A66 goes through them: an attack that has hit is not tested again)
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int side = 0; side < 2; side++) {
            for (uint32_t n = 0; n < kObjects; n++) {
                const uint32_t at = At(side) + kObjectSize * n;
                const uint32_t list = Long(b, at + kPicture) & 0xFFFFFF;
                const int is = fight::Byte(b, at + kAttacks);
                if (fight::Byte(b, at) == 0xFF || !list || (n && ((is & 3) == 0 || (is & 3) == 3 || is & 0x40))) {
                    continue;
                }
                const uint32_t picture = list + static_cast<uint32_t>(fight::Word(b, at + kInList));
                if (n == 0) {
                    Add(out, b, side, at, kAttackBoxes, Rom(b, picture + 8), HitBox::Push);
                    Add(out, b, side, at, kHurtBoxes, Rom(b, picture + 9), HitBox::Hurt);
                    Add(out, b, side, at, kHurtBoxes, Rom(b, picture + 10), HitBox::Hurt);
                }
                if (Rom(b, picture + 12) && !(fight::Byte(b, at + kHit) & 1)) {
                    const HitBox::Kind kind = n ? HitBox::ShotAttack : HitBox::Attack;
                    Add(out, b, side, at, kAttackBoxes, Rom(b, picture + 11), kind);
                    Add(out, b, side, at, kAttackBoxes, Rom(b, picture + 14), kind);
                }
            }
        }
    }

    // The model viewer (runtime/model.h). What a fighter is doing (+04) is a script, as 009B30 looks it up: 059C2C has each
    // character's record, there (+04) a list of words to its scripts, each eight bytes about it all and sixteen a step (+26 and
    // +2A: which): its picture (+08), its time (+0A), its place (+10), its boxes, and how it is turned (+21; bit 3: the last)
    constexpr uint32_t kRecords = 0x059C2C, kShown = 0x08, kLeft = 0x0A, kPlace = 0x10, kAll = 0x20, kTurned = 0x21;
    // The select screen's choice, a number into its list at 060F48, and the routine that takes it; the stage, the last thing the
    // screen sets
    constexpr uint32_t kChoice = 0x10464C, kChoices = 0x060F48, kChoose = 0x05DCDE, kStage = 0x101EB0, kStageSet = 0x05C1EC;
    // A fighter's animation, the test that parts the two (and past it), and the routine that draws an object (A0 the fighter's
    // block, A1 the object's)
    constexpr uint32_t kAnimate = 0x009B30, kPart = 0x00D04C, kParted = 0x00D1EA, kDraw = 0x009780;
    // (the last boss's place in that list, each one's colours, and the game's routines for a fighter)
    constexpr uint32_t kColours = 0x05DC10, kSetUp = 0x0104C2, kLoadColours = 0x00810E;
    constexpr int kLastBoss = 12, kPerList = 0x100;

    uint32_t RomLong(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(RomWord(b, at) & 0xFFFF) << 16 | static_cast<uint32_t>(RomWord(b, at + 2) & 0xFFFF);
    }
    // A character by its place in the select screen's list
    int Character(const Board &b, int choice) {
        return RomWord(b, kChoices + 18 * static_cast<uint32_t>(choice) + 14);
    }
    struct Step {
        uint32_t script = 0, step = 0;
        int time = 0;
        uint32_t picture = 0, place = 0; // (and how it is turned)
        bool Same(const Step &o) const { return picture == o.picture && place == o.place; }
    };
    using Shown = model::Shown<Step>;
    uint32_t ScriptOf(const Board &b, int choice, int, int index) {
        const uint32_t record = RomLong(b, kRecords + 4 * static_cast<uint32_t>(Character(b, choice)));
        const uint32_t list = RomLong(b, record + 4) & 0xFFFFFF, n = 2 * static_cast<uint32_t>(index);
        // (the list goes on to the first script)
        return n < static_cast<uint32_t>(RomWord(b, list) & 0xFFFF) ? list + static_cast<uint32_t>(RomWord(b, list + n) & 0xFFFF) : 0;
    }
    Shown Expand(const Board &b, int, uint32_t script) {
        Shown s;
        for (uint32_t at = script + 8; s.steps.size() < 0x80; at += 16) {
            s.steps.push_back({script, static_cast<uint32_t>(s.steps.size()), std::clamp(static_cast<int>(Rom(b, at + 1)), 1, 250),
                               static_cast<uint32_t>(Rom(b, at)) << 8 | (Rom(b, at + 15) & 3), RomLong(b, at + 2)});
            if (Rom(b, at + 15) & 8) {
                break;
            }
        }
        model::EndIfHeld(s);
        return s;
    }
    using States = model::Scripts<Step, ScriptOf, Expand, 1, kPerList>;

    // What the viewer wants, for the hooks: good only until the frame after the one it was asked in
    struct Wanted {
        uint64_t chosen = 0, viewed = 0; // the frames after which
        int stage = 0, character = 0;
        uint32_t frame = 0;
        bool shadow = false, again = false; // (again: the standing is to start over)
    } g_wanted;
    bool Viewed(const M68K &c) {
        return static_cast<const Board &>(c.bus).frame <= g_wanted.viewed;
    }
    bool Choose(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame <= g_wanted.chosen) {
            // (the last boss has no face for the screens that follow: another's until the match is there)
            fight::SetWord(b, kChoice, static_cast<uint16_t>(g_wanted.character == kLastBoss ? kLastBoss - 1 : g_wanted.character));
        }
        return false;
    }
    bool SetStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame <= g_wanted.chosen) {
            fight::SetWord(b, kStage, static_cast<uint16_t>(g_wanted.stage));
        }
        return false;
    }
    // The last boss in the first fighter's place, by the game's own routines: the one that sets a fighter up (A0, D0 its object,
    // D1 the character, D2 its colours) and the one that loads the two's colours
    void BringLastBoss(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        uint32_t kept[16];
        const uint32_t pc = c.pc;
        for (int i = 0; i < 8; i++) {
            kept[i] = c.d[i];
            kept[8 + i] = c.a[i];
        }
        c.a[0] = At(0);
        c.d[0] = c.d[3] = 0;
        c.d[1] = static_cast<uint32_t>(Character(b, kLastBoss));
        c.d[2] = static_cast<uint32_t>(RomWord(b, kColours + 2 * kLastBoss)) << 8;
        c.CallGuest(kSetUp);
        c.a[3] = At(0);
        c.a[4] = At(1);
        c.d[1] = 0x30;
        c.CallGuest(kLoadColours);
        for (int i = 0; i < 8; i++) {
            c.d[i] = kept[i];
            c.a[i] = kept[8 + i];
        }
        c.pc = pc;
    }
    // The first fighter's picture this frame, as chosen (A1; D0: what the routine answers, nothing has ended)
    bool Animate(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t at = At(0);
        if (!Viewed(c) || (c.a[1] & 0xFFFFFF) != at) {
            return false;
        }
        if (g_wanted.character == kLastBoss && fight::Byte(b, at) != Character(b, kLastBoss)) {
            BringLastBoss(c);
            g_wanted.again = true;
        }
        if (!g_wanted.frame) {
            if (g_wanted.again) {
                g_wanted.again = false;
                c.d[0] = 0x80000000; // (what it stands with, from its start)
            }
            return false;
        }
        const Step step = States::StepOf(b, g_wanted.character, g_wanted.frame);
        const uint32_t in = 8 + 16 * step.step, from = step.script + in;
        fight::SetWord(b, at + kPicture, static_cast<uint16_t>(step.step << 8 | step.script >> 16));
        fight::SetWord(b, at + kPicture + 2, static_cast<uint16_t>(step.script));
        fight::SetWord(b, at + kInList, static_cast<uint16_t>(in));
        fight::SetWord(b, at + kShown, Rom(b, from));
        fight::SetWord(b, at + kLeft, 2);
        fight::SetWord(b, at + kPlace, static_cast<uint16_t>(RomWord(b, from + 2)));
        fight::SetWord(b, at + kPlace + 2, static_cast<uint16_t>(RomWord(b, from + 4)));
        fight::SetByte(b, at + kAll, Rom(b, step.script + 7));
        fight::SetByte(b, at + kTurned, Rom(b, from + 15));
        fight::SetWord(b, at + kFacing, static_cast<uint16_t>(fight::Word(b, at + kFacing) & 0x37FF));
        c.d[0] = 0;
        Return(c);
        return true;
    }
    // Nothing of the second fighter is drawn, nor pushes the first, nor is hit
    bool Draw(M68K &c) {
        const uint32_t at = c.a[1] & 0xFFFFFF;
        if (!Viewed(c) || at < At(1) || at >= At(2)) {
            return false;
        }
        Return(c);
        return true;
    }
    bool Part(M68K &c) {
        if (Viewed(c)) {
            c.pc = kParted;
            return true;
        }
        return false;
    }
    bool TestBoxes(M68K &c) {
        if (Viewed(c)) {
            Return(c);
            return true;
        }
        return fight::BoxesTested(c);
    }
    void Stand(Board &b, uint32_t at, int x) {
        fight::SetWord(b, at + kX, static_cast<uint16_t>(x));
        fight::SetWord(b, at + kY, static_cast<uint16_t>(kZero));
    }
    void ShowFrame(Board &b, int character, uint32_t frame) {
        static int place = 0;
        if (frame) {
            if (!g_wanted.frame) {
                place = UWord(b, At(0) + kX);
            }
            Stand(b, At(0), place);
        } else if (g_wanted.frame) {
            Stand(b, At(0), place);
            g_wanted.again = true;
        }
        g_wanted.frame = frame;
        g_wanted.character = character;
    }
    void Keep(Board &b, bool shadow) {
        g_wanted.viewed = b.frame + 1;
        g_wanted.shadow = shadow;
        Stand(b, At(1), UWord(b, At(0) + kX) + 0x10);
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Gowcaizer", "Captain Atlantis", "Karin", "Fudomaru", "Marion", "Shaia", "Shen Long", "Kyosuke Shigure", "Hellstinger", "Brider",
                            "Platonic Twins", "Ohga", "Galstan"};
            // (each stage has its owner's number, 05C1C8; Galstan's, 7, is Ohga's again)
            m.stages = {"Hellstinger's", "Gowcaizer's", "Captain Atlantis's", "Fudomaru's", "Karin's", "Platonic Twins'", "Shen Long's", "Kyosuke Shigure's",
                        "Brider's", "Shaia's", "Marion's", "Ohga's"};
            m.choose = [](Board &b, int character, int stage) {
                g_wanted.character = character;
                g_wanted.stage = stage < 7 ? stage : stage + 1;
                g_wanted.chosen = b.frame + 1;
            };
            m.ready = Fighting;
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                Stand(b, At(0), kZero);
            };
            m.keep = Keep;
            States::Fill(m);
            m.showFrame = ShowFrame;
            // (32 and 3A: the faces by the life bars; 60: the shadow)
            m.kind = [](uint8_t palette) {
                return palette == 0x32 || (palette >= 0x38 && palette < 0x40) || (palette == 0x60 && !g_wanted.shadow) ? NeoVideo::Parts::Neither
                       : palette >= 0x30 && palette < 0x38                                                            ? NeoVideo::Parts::Model
                                                                                                                      : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                const float px = ScreenX(b, static_cast<float>(UWord(b, At(0) + kX) - kZero));
                x = static_cast<int>((px - kMiddle) * Scale(b)) + kMiddle;
                y = kGroundOnScreen + static_cast<int>(static_cast<float>(UWord(b, kCameraY) - kZero) / 64.0f);
            };
            return m;
        }();
        return d;
    }

    // The characters' colours: a palette each, and its second set's after it (Shaia has another two; the last one is drawn in Ohga's).
    // Player 1's go to 30 on and player 2's to 38 on
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c;
            c.sets = {"A", "D"};
            c.palette = [](const Board &b, int character, int set, int row, uint16_t out[]) {
                constexpr uint8_t kWhere[] = {4, 6, 10, 8, 32, 28, 12, 16, 0, 22, 34, 36, 36};
                constexpr int kShaia = 5;
                const int first = kWhere[character] + (character == kShaia ? 2 * row : 0);
                return (row == 0 || character == kShaia) && colours::InProgram(b, 0x090DE2 + 32 * static_cast<uint32_t>(first + set), out);
            };
            c.firstPalette[0] = 0x30;
            c.firstPalette[1] = 0x38;
            c.rows = 0x3;
            c.parts = [](const Board &b, int character) { return colours::PartsOf(gowcaizr::kColourParts, TheColours().rows, b, character); };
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
            // (from C0 on, but for the shadows' FC; the fighters' are 30 to 3F)
            t.scenery = [](int, uint8_t palette) { return palette >= 0xC0 && palette != 0xFC; };
            t.fighter = [](int, uint8_t palette) { return palette >= 0x30 && palette < 0x40; };
            // (the middle of the picture, from the middle of the stage: 240 pixels of it to a side)
            t.camera = [](const Board &b, guest::Camera &c) {
                c = {(UWord(b, kCameraX) - kZero) / 64, -240, 240, std::max(0, (UWord(b, kCameraY) - kZero) / 64)};
            };
            t.aim = [](Board &b, int x, int) {
                for (int p = 0; p < 2; p++) {
                    fight::SetWord(b, At(p) + kX, static_cast<uint16_t>(kZero + 16 * (x + (p ? 30 : -30))));
                }
            };
            t.floor = kGroundOnScreen;
            t.tunes = {0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2D, 0x2E, 0x2F, 0x30, 0x31};
            return t;
        }();
        f.stages = &stages;
        // (the whole stage is loaded into the sprites after 103FA4, as many as 103FA6 says)
        f.stageAtPicture = true;
        f.boardsWalls = true;
        f.stageColumns = [](Board &b) {
            const int first = UWord(b, 0x103FA4) + 1, count = UWord(b, 0x103FA6);
            if (count > 0 && first + count <= 381) {
                b.video.strip = {first, first + count - 1, 377}; // (377 on: the portraits)
            }
        };
        f.fighting = Fighting;
        f.joinTogether = true;   // (a second player's Start as its How to play comes up counts only from the match)
        f.selectAfterJoin = 750; // (its How to play, then the select screen)
        f.selectClock = 0x1045E3;
        f.selectClockFirst = 1;
        f.chosen = [](const Board &b, int p) { return fight::Byte(b, kChosen + static_cast<uint32_t>(p)) == 2; };
        f.round = [](const Board &b) { return fight::Word(b, kRoundsBefore) + 1; };
        f.screenX = [](const Board &b, int p) {
            const float x = ScreenX(b, static_cast<float>(UWord(b, At(p) + kX) - kZero));
            return static_cast<int>((x - kMiddle) * Scale(b)) + kMiddle;
        };
        f.airborne = [](const Board &b, int p) { return UWord(b, At(p) + kY) > kZero; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, At(p) + kFacing) & 2) == 0; };
        f.life = [](const Board &b, int p) { return static_cast<int>(static_cast<int16_t>(fight::Word(b, At(p) + kLife))); };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, At(p) + kLife, static_cast<uint16_t>(life)); };
        f.lifeFull = kLifeFull;
        f.clockValue = [](const Board &b) { return static_cast<int>(fight::Byte(b, kSeconds)); };
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kSeconds)) {
                fight::SetByte(b, kSeconds, kRoundSeconds);
            }
        };
        f.act = [](const Board &b, int p) {
            const int doing = fight::Byte(b, At(p) + kDoing), is = fight::Byte(b, At(p) + kAttacks);
            return doing == 3 || doing == 5                   ? fight::Act::Guard
                   : fight::Byte(b, At(p) + kHit) & 0x80      ? fight::Act::Hit
                   : (is & 3) == 0 && (is & 0xC0 || doing == 6) ? fight::Act::Free
                                                              : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) {
            const uint32_t plays = p ? 0x103A16 : kPlays;
            fight::SetByte(b, plays, fight::Byte(b, plays) & 0xFE);
            fight::SetByte(b, kChosen + static_cast<uint32_t>(p), 2);
            fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1);
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotAttack;
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            if (Scale(b) >= 1.0f || Scale(b) <= 0.0f) {
                return false;
            }
            z.scale = Scale(b);
            z.x = kMiddle;
            z.y = kGroundOnScreen;
            return true;
        };
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBoxTest, "boxes tested", TestBoxes);
                AddHook(kChoose, "character chosen", Choose);
                AddHook(kStageSet, "stage chosen", SetStage);
                AddHook(kAnimate, "picture chosen", Animate);
                AddHook(kDraw, "fighter drawn", Draw);
                AddHook(kPart, "fighters parted", Part);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6A7F, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
