// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Master's: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
// Work RAM base (a6) is 108000. Two rows of eight objects, 100 bytes each: 100000 player 1's, 101000 player 2's; the first
// of a row is the fighter, the others what they throw. In an object:
//   +00              x on the picture from its middle, 1/128 pixel; +B0 x in the stage and +B2 the height, 1/64 pixel
//   +28              nonzero while the object is there
//   +48, +A7         it cannot be hit while either is not 0
//   +50              life (D0 full)
//   +84              facing left; +87 the character
//   +90, +92         the numbers of its attack's boxes and its body's (the tables at 018374 and 03216C, by character)
//   +A0, +A1         its attack is out: not 0, and bit 7; +A2 bit 0 it has landed
//   +AC, +AE         the POWER gauge: 1 filling, 60 full
//   +D0              what it is doing (a word): 00xx free, 010x guarding, 011x crouching or landing, 02xx attacking, 03xx hit
// Each side at 10C040 and 10C080: +03 its character chosen, +07 the computer's.
//   10C009           the rounds decided; 10C00A a bit a side, a person's; 10C021 the clock (BCD); 10C028 bit 0 a round is fought
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>
#include <map>
#include <vector>

namespace neogecomp {

namespace {
    constexpr uint32_t kRows[2] = {0x100000, 0x101000}, kObjectSpace = 0x100, kObjects = 8;
    constexpr uint32_t kSides = 0x10C040, kSideSpace = 0x40, kChosen = 3, kComputer = 7;
    constexpr uint32_t kRounds = 0x10C009, kPersons = 0x10C00A, kClock = 0x10C021, kFought = 0x10C028, kUserMode = 0x10FDAF;
    // In an object
    constexpr uint32_t kScreenX = 0x00, kThere = 0x28, kSafe = 0x48, kLife = 0x50, kFacing = 0x84, kCharacter = 0x87, kAttack = 0x90, kBody = 0x92,
                       kOut = 0xA0, kOutNow = 0xA1, kLanded = 0xA2, kDown = 0xA7, kPowerMode = 0xAC, kPower = 0xAE, kHeight = 0xB2, kDoing = 0xD0;
    constexpr int kPowerFull = 0x60;
    constexpr uint32_t kCamera = 0x10C900; // (the picture's middle across, and how far up it is)
    // The program's tables: by character, then by number, a long to the boxes
    constexpr uint32_t kAttacks = 0x018374, kBodies = 0x03216C;
    constexpr float kMiddle = 160, kGround = 192;

    int RomWord(const Board &b, uint32_t at) {
        return at + 1 < b.program.size() ? static_cast<int16_t>(b.program[at] << 8 | b.program[at + 1]) : -1;
    }
    uint32_t RomLong(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(RomWord(b, at) & 0xFFFF) << 16 | static_cast<uint32_t>(RomWord(b, at + 2) & 0xFFFF);
    }
    uint32_t Side(int player) {
        return kSides + kSideSpace * static_cast<uint32_t>(player);
    }

    // How much more of the stage the wider picture shows on a side
    int Room(const Board &b, bool right) {
        const int camera = fight::Word(b, 0x10C900);
        return std::clamp(right ? 320 - camera : camera + 320, 0, NeoVideo::kMargin);
    }

    // The two faces beside the clock stay with it, among the sprites of what else there is
    void Faces(Board &b) {
        auto &video = b.video;
        const auto &v = video.s.vram;
        video.viewLeft = Room(b, true) - Room(b, false) - NeoVideo::kMargin;
        std::fill_n(video.sceneOffset, 381, 0);
        for (int n = 1; n < 381; ++n) {
            const int x = v[0x8400 + n] >> 7, y = (512 - (v[0x8200 + n] >> 7)) & 511;
            if (y == 8 && (v[0x8200 + n] & 63) == 3 && (x == 96 || x == 160)) {
                video.sceneOffset[n] = video.viewLeft + NeoVideo::kMargin;
            }
        }
    }

    // A fighter is stopped 128 pixels from the camera's X, 64 to a pixel. As a distance (its side in D1's or D0's sign) or a
    // place in register Value is about to be tried against that, it is taken back by as much more as the wider picture shows
    template<int Value, int Sign, bool distance> bool WideWall(M68K &c) {
        const auto &b = static_cast<Board &>(c.bus);
        if (fight::WideArena(b)) {
            const bool right = static_cast<int16_t>(c.d[Sign]) >= 0;
            const int room = Room(b, right) * 64;
            c.d[Value] += static_cast<uint32_t>(right || distance ? -room : room);
        }
        return false;
    }

    // Of the two, one past his wall is put back by how much further apart than a screen's 256 pixels they are (D6, 64 to a
    // pixel, unsigned): than the wider picture's
    bool WideApart(M68K &c) {
        const auto &b = static_cast<Board &>(c.bus);
        if (fight::WideArena(b)) {
            const int apart = static_cast<uint16_t>(c.d[6]) - (Room(b, false) + Room(b, true)) * 64;
            c.d[6] = (c.d[6] & 0xFFFF0000) | static_cast<uint32_t>(std::max(apart, 0));
        }
        return false;
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && (fight::Byte(b, kFought) & 1) != 0 && fight::Byte(b, kRows[0] + kThere) && fight::Byte(b, kRows[1] + kThere);
    }

    // The boxes at a table's number (016A88): after 20 bytes about them all, 16 bytes each to FFFF: x and width, height and how
    // far up, 1/64 pixel, the x the other way about for one facing left
    void Add(std::vector<HitBox> &out, const Board &b, uint32_t at, HitBox::Kind kind, int owner, uint32_t table, uint32_t number) {
        const uint32_t list = RomLong(b, table + 4u * fight::Byte(b, at + kCharacter));
        uint32_t box = RomLong(b, list + 4u * number) + 0x20;
        const float x = kMiddle + static_cast<float>(fight::Word(b, at + kScreenX)) / 128.0f;
        const float y = kGround - static_cast<float>(fight::Word(b, at + kHeight)) / 64.0f;
        const bool left = fight::Byte(b, at + kFacing) != 0;
        for (int n = 0; n < 8 && (RomWord(b, box) & 0xFFFF) != 0xFFFF; n++, box += 0x10) {
            const float near = static_cast<float>(RomWord(b, box)) / 64.0f, wide = static_cast<float>(RomWord(b, box + 2) & 0xFFFF) / 64.0f;
            const float low = static_cast<float>(RomWord(b, box + 4)) / 64.0f, tall = static_cast<float>(RomWord(b, box + 6) & 0xFFFF) / 64.0f;
            HitBox one{left ? x - near - wide : x + near, y - low - tall, left ? x - near : x + near + wide, y - low, kind};
            one.owner = static_cast<uint8_t>(owner);
            out.push_back(one);
        }
    }

    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            for (uint32_t n = 0; n < kObjects; n++) {
                const uint32_t at = kRows[p] + kObjectSpace * n;
                if (!fight::Byte(b, at + kThere)) {
                    continue;
                }
                const uint32_t body = static_cast<uint32_t>(fight::Word(b, at + kBody) & 0xFFFF), attack = static_cast<uint32_t>(fight::Word(b, at + kAttack) & 0xFFFF);
                if (body && !fight::Byte(b, at + kSafe) && !fight::Byte(b, at + kDown)) {
                    Add(out, b, at, n ? HitBox::ShotHurt : HitBox::Hurt, p, kBodies, body);
                }
                if (attack && fight::Byte(b, at + kOut) && (fight::Byte(b, at + kOutNow) & 0x80) && !(fight::Byte(b, at + kLanded) & 1)) {
                    Add(out, b, at, n ? HitBox::ShotAttack : HitBox::Attack, p, kAttacks, attack);
                }
            }
        }
    }

    // The model viewer (runtime/model.h). A fighter's actions are scripts (its side's +20 the table of its character's: by the
    // action's high byte a list, by the low byte the script; 005AEA begins one, 01315E goes through it): words, each a command's
    // number (the routines at 0132DC) with its own bytes after it, to a 0, where the fighter waits as long as the script said
    constexpr uint32_t kSideCharacter = 0x04, kActions = 0x002B36;
    constexpr uint32_t kFreeze = 0x8E, kPicture = 0x80, kWeapon = 0xD80, kThrown = 0xE80, kShadow = 0xC80, kPlaceX = 0xB0, kScript = 0xD2, kStarted = 0xC0, kPush = 0x98, kView = 0x10C808;
    constexpr int kLists = 8, kPerList = 128, kStand = 0x10;
    constexpr size_t kMostSteps = 0x100;
    // How many bytes follow each command
    constexpr const char *kFollow =
        "0000000060006060"
        "6000666200000000"
        "6666000066666666"
        "2222622226202200"
        "2222222222220000"
        "2222222222200000"
        "0022002222222222"
        "0000000000000000"
        "2000222222002222"
        "2200002022220000"
        "2002222220000000"
        "2222222200000000"
        "0000000000002000"
        "0002000066600260"
        "0020660022044200"
        "0000000000000000";

    struct Step {
        uint16_t body = 0, weapon = 0, thrown = 0; // (three pictures: the fighter's, its weapon's, and one more)
        int time = 0;
        bool Same(const Step &o) const { return body == o.body; }
    };
    using Shown = model::Shown<Step>;
    uint32_t ScriptOf(const Board &b, int character, int list, int index) {
        return model::ScriptIn(b, RomLong(b, kActions + 0x20u * static_cast<uint32_t>(character) + 4u * static_cast<uint32_t>(list)), index, kPerList);
    }
    Shown Expand(const Board &b, int character, uint32_t at) {
        Shown s;
        Step now;
        std::map<uint32_t, int> been; // (where in the script a step began)
        int left[4] = {}, time = -1;
        uint32_t back = 0;
        for (int n = 0; n < 0x1000 && s.steps.size() < kMostSteps; n++) {
            been.emplace(at, static_cast<int>(s.steps.size()));
            const uint32_t command = static_cast<uint32_t>(RomWord(b, at) & 0xFFFF);
            const uint16_t word = static_cast<uint16_t>(RomWord(b, at + 2));
            if (command > 0xFF) {
                return {};
            }
            const uint32_t to = RomLong(b, at + 4), after = at + 2 + static_cast<uint32_t>(kFollow[command] - '0');
            at = after;
            if (!command) {
                if (now.body || now.weapon || now.thrown) {
                    now.time = std::clamp(time < 0 ? 30 : time, 1, 250);
                    // (a character's pictures are numbered from 1000 times one more than its own number: the few of others among
                    // them are left there, Sasuke's jump most often, and are drawn in the wrong colours)
                    if (time && (!now.body || now.body >> 12 == character + 1)) {
                        s.steps.push_back(now);
                    }
                }
                if (time < 0) {
                    break; // (for ever)
                }
                time = -1;
            } else if (command == 0x30 || command == 0x3A) {
                time = word;
            } else if (command == 0x38) {
                time = 1; // (as long as the other fighter's)
            } else if (command == 0x31 || command == 0x84) {
                now.body = word;
            } else if (command == 0x85 || command == 0x86) {
                now.body = word;
                now.weapon = static_cast<uint16_t>(word + 1); // (as with its weapon in hand, 013E14)
            } else if (command == 0x87) {
                now.body = static_cast<uint16_t>(word + (character << 12));
                now.weapon = static_cast<uint16_t>(now.body + 1);
            } else if (command == 0x88) {
                now.weapon = word;
            } else if (command == 0x89) {
                now.thrown = word;
            } else if (command == 0x28) {
                const auto found = been.find(to);
                if (found != been.end()) {
                    s.round = found->second;
                    break;
                }
                at = to;
            } else if (command == 0x10) {
                back = at;
                at = to;
            } else if (command == 0x11) {
                if (!back) {
                    break;
                }
                at = back;
            } else if (command == 0x16) {
                int &times = left[word >> 8 & 3];
                times = times ? times - 1 : (word & 0xFF) + 1;
                if (times > 1) {
                    at = to;
                } else {
                    times = 0;
                }
            } else if (command == 0x32 || command == 0x3F || command == 0xE0) {
                break; // (on to another action, or gone)
            } else if (command >= 0xE8 && command <= 0xED) {
                // (pairs of bytes to one that begins with FF, or of words to FFFF)
                const bool words = command >= 0xEA && command <= 0xEC;
                at = after - (words ? (command == 0xEA ? 0u : 4u) : 2u);
                for (int pair = 0; pair < 0x100; pair++) {
                    const uint32_t first = static_cast<uint32_t>(RomWord(b, at) & 0xFFFF);
                    at += 2;
                    if (words ? first == 0xFFFF : first >= 0xFF00) {
                        break;
                    }
                    at += words ? 2 : 0;
                }
            }
        }
        model::EndIfHeld(s);
        return s;
    }
    using Actions = model::Scripts<Step, ScriptOf, Expand, kLists, kPerList>;
    void ShowFrame(Board &b, int character, uint32_t frame) {
        constexpr uint32_t at = kRows[0];
        fight::SetWord(b, at + kHeight, 0);
        fight::SetWord(b, at + kStarted, 0);
        fight::SetWord(b, at + 0x26, 0xFFFF);
        fight::SetByte(b, at + kFacing, 0);
        fight::SetByte(b, at + 0x21, 0);
        if (!frame) {
            // (standing, begun as the game begins an action)
            fight::SetByte(b, at + kFreeze, 0);
            fight::SetWord(b, at + kDoing, kStand);
            fight::SetWord(b, at + kScript, 0);
            fight::SetWord(b, at + kStarted, kStand);
            return;
        }
        const Step step = Actions::StepOf(b, character, frame);
        // (held as by a hit: its script waits)
        fight::SetByte(b, at + kFreeze, 2);
        fight::SetWord(b, at + kDoing, 0);
        fight::SetWord(b, at + kPicture, step.body);
        fight::SetWord(b, at + kWeapon, step.weapon);
        fight::SetWord(b, at + kThrown, step.thrown);
    }
    // The second fighter with no picture, no boxes and nothing to do, a step ahead of the first
    void Keep(Board &b, bool shadow) {
        constexpr uint32_t two = kRows[1];
        fight::SetByte(b, two + kFreeze, 2);
        fight::SetWord(b, two + kDoing, 0);
        for (uint32_t picture : {kPicture, kWeapon, kThrown, kShadow, kAttack, kBody, kPush}) {
            fight::SetWord(b, two + picture, 0);
        }
        fight::SetWord(b, two + kPlaceX, static_cast<uint16_t>(fight::Word(b, kRows[0] + kPlaceX) + 0x800));
        fight::SetWord(b, two + kHeight, 0);
        // (what is over the stage: the names from sprite 369 on, and the faces, drawn as the round began: no lines high)
        auto &v = b.video.s.vram;
        for (int n = 1; n < 381; ++n) {
            const int x = v[0x8400 + n] >> 7, y = (512 - (v[0x8200 + n] >> 7)) & 511;
            if (n >= 369 || (y == 8 && (v[0x8200 + n] & 63) == 3 && (x == 96 || x == 160))) {
                v[0x8200 + n] &= ~0x3F;
            }
        }
        fight::SetWord(b, kRows[0] + kShadow, shadow ? static_cast<uint16_t>(0x100 + fight::Byte(b, kRows[0] + kCharacter)) : 0);
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Sasuke", "Kamui", "Raiga", "Tenho", "Karasu", "Houoh", "Natsume", "Goemon", "Unzen", "Kasumi", "Ranmaru", "Nobunaga"};
            // (each is a character's, in their order)
            m.stages = {"Waterfall", "Lake pier", "Wasteland at dusk", "Bamboo grove", "Crows' field", "Moonlit shore", "Palace", "Cavern",
                        "Shrine gate", "Castle balcony", "Battle camp", "Nobunaga's hall"};
            // (each side's character once both have chosen; the stage is the second's, 00275C)
            m.choose = [](Board &b, int character, int stage) {
                if (fight::Byte(b, Side(0) + kChosen) && fight::Byte(b, Side(1) + kChosen)) {
                    fight::SetByte(b, Side(0) + kSideCharacter, static_cast<uint8_t>(character));
                    fight::SetByte(b, Side(1) + kSideCharacter, static_cast<uint8_t>(stage));
                }
            };
            m.ready = Fighting;
            m.begin = [](Board &b) {
                fight::SetWord(b, kRows[0] + kPlaceX, 0);
                fight::SetByte(b, kRows[0] + kFacing, 0);
                fight::SetWord(b, kView, 0); // (it moves only for a fighter near its edge, 017F5E)
            };
            m.keep = Keep;
            Actions::Fill(m);
            m.showFrame = ShowFrame;
            m.kind = [](uint8_t palette) { return palette >= 0x40 && palette < 0x50 ? NeoVideo::Parts::Model : NeoVideo::Parts::Stage; };
            m.anchor = [](const Board &b, int &x, int &y) {
                x = static_cast<int>(kMiddle) + fight::Word(b, kRows[0] + kScreenX) / 128;
                y = static_cast<int>(kGround) - fight::Word(b, kRows[0] + 2) / 128;
            };
            return m;
        }();
        return d;
    }

    // The characters' colours: a set is 16 palettes, everyone's first ones in a row and then the second ones (the game has other
    // things in four of them). Player 1's go to 40 on and player 2's to 50 on
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c;
            c.sets = {"A", "B"};
            c.palette = [](const Board &b, int character, int set, int row, uint16_t out[]) {
                return colours::InProgram(b, (set ? 0x182E90 : 0x18166C) + 32 * static_cast<uint32_t>(16 * character + row), out);
            };
            c.firstPalette[0] = 0x40;
            c.firstPalette[1] = 0x50;
            c.rows = 0xF0FF;
            c.parts = [](const Board &b, int character) { return colours::PartsOf(ninjamas::kColourParts, TheColours().rows, b, character); };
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
            // (from B0 on; the fighters' are 40 to 5F)
            t.scenery = [](int, uint8_t palette) { return palette >= 0xB0; };
            t.fighter = [](int, uint8_t palette) { return palette >= 0x40 && palette < 0x60; };
            // (the middle of the picture, from the middle of the stage: 320 pixels of it to a side)
            t.camera = [](const Board &b, guest::Camera &c) { c = {fight::Word(b, kCamera), -320, 320, std::max<int>(0, fight::Word(b, kCamera + 2))}; };
            // (the camera follows who comes further than 80 pixels from its middle)
            t.aim = [](Board &b, int x, int) {
                const guest::Stand at = guest::StandFor(fight::Word(b, kCamera), x, -80, 80);
                fight::SetWord(b, kRows[0] + kPlaceX, static_cast<uint16_t>(at.one * 64));
                fight::SetWord(b, kRows[1] + kPlaceX, static_cast<uint16_t>(at.two * 64));
            };
            t.floor = static_cast<int>(kGround);
            t.tunes = {0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB};
            return t;
        }();
        f.stages = &stages;
        f.fighting = Fighting;
        // Secret characters: Ranmaru and Nobunaga (as the code at the select screen sets it: 00D9CE)
        f.secretAt = 0x10C007;
        f.secretBits = 0x01;
        f.selectAfterJoin = 1140; // (its How to play, then the select screen)
        f.selectClock = 0x1030F7;
        f.selectClockFirst = 1;
        f.chosen = [](const Board &b, int p) { return fight::Byte(b, Side(p) + kChosen) != 0; };
        f.round = [](const Board &b) { return fight::Byte(b, kRounds) + 1; };
        f.screenX = [](const Board &b, int p) { return static_cast<int>(kMiddle) + fight::Word(b, kRows[p] + kScreenX) / 128; };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, kRows[p] + kHeight) > 0; };
        f.facingRight = [](const Board &b, int p) { return fight::Byte(b, kRows[p] + kFacing) == 0; };
        f.life = [](const Board &b, int p) { return static_cast<int>(fight::Byte(b, kRows[p] + kLife)); };
        f.setLife = [](Board &b, int p, int life) { fight::SetByte(b, kRows[p] + kLife, static_cast<uint8_t>(life)); };
        f.lifeFull = 0xD0;
        // (filled as the game adds to it: 00720C, only in its mode 1)
        f.fillPower = [](Board &b, int p) {
            if (fight::Byte(b, kRows[p] + kPowerMode) == 1) {
                fight::SetByte(b, kRows[p] + kPower, kPowerFull);
            }
        };
        f.clockValue = [](const Board &b) { return static_cast<int>(fight::Byte(b, kClock)); };
        f.holdClock = [](Board &b) { fight::SetByte(b, kClock, 0x99); };
        f.act = [](const Board &b, int p) {
            const int doing = fight::Word(b, kRows[p] + kDoing);
            if (doing >= 0x100 && doing < 0x110) {
                return fight::Act::Guard;
            }
            if (doing >= 0x300 || (doing >= 0x60 && doing < 0x70)) {
                return fight::Act::Hit;
            }
            return doing >= 0x200 ? fight::Act::Busy : fight::Act::Free;
        };
        f.givenToPerson = [](Board &b, int p) {
            fight::SetByte(b, Side(p) + kComputer, 0);
            fight::SetByte(b, kPersons, static_cast<uint8_t>(fight::Byte(b, kPersons) | 1 << p));
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack;
        // (where the game tests them: the fighters' attacks, then what they throw)
        f.strip = {1, 60, 369}; // the stage, then the life bars
        f.stageAtPicture = true;
        f.stageColumns = Faces;
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x017EEA, "wide walls", WideWall<1, 0, true>);
                AddHook(0x017F78, "wide walls", WideWall<4, 1, true>);
                AddHook(0x017F9E, "wide walls", WideWall<5, 1, true>);
                AddHook(0x017FE4, "wide distance", WideApart);
                AddHook(0x018320, "wide walls", WideWall<0, 0, false>);
                AddHook(0x01832E, "wide walls", WideWall<0, 0, false>);
                AddHook(0x018352, "wide walls", WideWall<0, 0, false>);
                AddHook(0x018360, "wide walls", WideWall<0, 0, false>);
                AddHook(0x016D00, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Adk, 0x6E66, 0, 0, 0, 0xFF, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
