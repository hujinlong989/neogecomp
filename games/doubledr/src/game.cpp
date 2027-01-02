// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Double Dragon: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
//   10042A, 10052A   the fighters, and from 10062A nineteen more objects (what is thrown, sparks), 100 bytes each:
//     +00            bit 0 it takes part in the hits (an object), bit 1 the round's last blow has landed, bit 6 player 2's
//     +01            bit 2: off the ground, or at the stage's edge; bit 4: off the ground; bit 5: facing left; bit 6: hits nothing
//     +06, +0A       across the stage and down it (words; 1E8 is the ground)
//     +1C            what it is doing (a word): to 2D free, 2E to 31 a guard, 32 to 57 hit, down or getting up
//     +1F            bit 3: an attack; bit 6: its attack has hit
//     +25            1 the computer plays it
//     +26            the damage it has taken (a word, 6800 all it can)
//     +2C            its picture's number (0 none)
//     +E6            its charge gauge (a word, 6800 full)
//   102242           the round's clock (BCD, 99 down; FF once the round is over)
//   102268           rounds fought before this one in the match (a word)
//   10226A           the routine the game runs each frame: 11310 Round 1, 11344 the fight, from 1140C its end
//   105AC8           the zoom (a word: 100 less this is the scale's 1/256ths)
//   105AD6           the stage's place at the middle of the picture; 105AEA, 105AEC how far up the picture is moved
//   102282, 102283   bit 6 set once player 1 and player 2 has chosen, whoever they chose (1003CA, 1003CC only say that
//                    Billy and Jimmy are taken)
// A picture's boxes (2E0002, a word each to its list) are ten bytes each: 00 another follows, 01 bit 6 where it can be
// hit, bit 7 its attack, then the middle across, the middle down, half the width and half the height. The first also
// pushes.
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x10042A, kThrown = 0x10062A, kObjectSize = 0x100, kThrownCount = 19;
    constexpr uint32_t kClock = 0x102242, kRoundsBefore = 0x102268, kRoutine = 0x10226A, kChosen = 0x102282;
    constexpr uint32_t kZoom = 0x105AC8, kCamera = 0x105AD6, kUp = 0x105AEA, kUpToo = 0x105AEC;
    constexpr uint32_t kPlayerIn = 0x10FDB6, kUserMode = 0x10FDAF;
    // In an object's block
    constexpr uint32_t kFlags = 0x00, kState = 0x01, kX = 0x06, kY = 0x0A, kDoing = 0x1C, kAttacks = 0x1F, kComputer = 0x25, kDamage = 0x26, kPicture = 0x2C, kCharge = 0xE6;
    // The program's tables and routines
    constexpr uint32_t kBoxLists = 0x2E0002, kBoxTest = 0x025576;
    constexpr uint32_t kRoundCall = 0x011310, kRoundOver = 0x011420;
    constexpr int kLifeFull = 0x6800, kGround = 0x1E8, kGroundOnScreen = 216, kMiddle = 160;

    uint32_t At(int player) {
        return kFighters + kObjectSize * static_cast<uint32_t>(player);
    }
    // The program, its second MB too
    uint8_t Rom(const Board &b, uint32_t address) {
        const size_t at = address >= 0x200000 && address < 0x300000 ? b.l.bankBase + (address & 0xFFFFF) : address;
        return at < b.program.size() ? b.program[at] : 0;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }

    bool Fighting(const Board &b) {
        const uint32_t routine = static_cast<uint32_t>(fight::Word(b, kRoutine) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, kRoutine + 2) & 0xFFFF);
        return fight::Byte(b, kUserMode) == 2 && routine >= kRoundCall && routine < kRoundOver && fight::GameRunning(b, At(0));
    }

    int ScreenX(const Board &b, uint32_t at) {
        return fight::Word(b, at + kX) - fight::Word(b, kCamera) + kMiddle;
    }
    float GroundY(const Board &b) {
        return static_cast<float>(kGroundOnScreen - fight::Word(b, kUp) - fight::Word(b, kUpToo));
    }

    void Add(std::vector<HitBox> &out, const Board &b, uint32_t at, uint32_t box, HitBox::Kind kind, int owner) {
        const int across = RomWord(b, box + 2), halfWide = RomWord(b, box + 6), halfHigh = RomWord(b, box + 8);
        const float x = static_cast<float>(ScreenX(b, at) + (fight::Byte(b, at + kState) & 0x20 ? across : -across));
        const float y = GroundY(b) + static_cast<float>(fight::Word(b, at + kY) - kGround + RomWord(b, box + 4));
        const float w = static_cast<float>(halfWide), h = static_cast<float>(halfHigh);
        HitBox found{x - w, y - h, x + w, y + h, kind};
        found.owner = static_cast<uint8_t>(owner);
        out.push_back(found);
    }
    // (as 25800 tests them: an attack that has hit is not tested again)
    void AddAll(std::vector<HitBox> &out, const Board &b, uint32_t at, int owner, bool thrown) {
        const int picture = fight::Word(b, at + kPicture) & 0xFFFF;
        if (!picture) {
            return;
        }
        const bool hitsNothing = fight::Byte(b, at + kState) & 0x40;
        const bool attacks = (fight::Byte(b, at + kAttacks) & 0x48) == 0x08 && !hitsNothing;
        uint32_t box = kBoxLists + 2 * static_cast<uint32_t>(RomWord(b, kBoxLists + 2 * static_cast<uint32_t>(picture)) & 0xFFFF);
        for (int n = 0; n < 8; n++, box += 10) {
            const uint8_t is = Rom(b, box + 1);
            if (!thrown && n == 0) {
                Add(out, b, at, box, HitBox::Push, owner);
            }
            if (!thrown && is & 0x40 && !hitsNothing) {
                Add(out, b, at, box, HitBox::Hurt, owner);
            }
            if (is & 0x80 && attacks) {
                Add(out, b, at, box, thrown ? HitBox::ShotAttack : HitBox::Attack, owner);
            }
            if (!Rom(b, box)) {
                break;
            }
        }
    }
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            AddAll(out, b, At(p), p, false);
        }
        for (uint32_t n = 0; n < kThrownCount; n++) {
            const uint32_t at = kThrown + kObjectSize * n;
            if (fight::Byte(b, at + kFlags) & 1) {
                AddAll(out, b, at, fight::Byte(b, at + kFlags) & 0x40 ? 1 : 0, true);
            }
        }
    }

    float Scale(const Board &b) {
        return static_cast<float>(0x100 - fight::Word(b, kZoom)) / 256.0f;
    }

    // The model viewer (runtime/model.h). What a fighter is doing (+1C) is a script, as 020B1A looks it up: from 2C0000 a word
    // to each character's (+1B) list, that a word to each of its 127, and there eight bytes about it all and eight a step
    // (+1E): how many are left after it, its flags (+02: turned over, its colours), its picture (+04), its time, and its
    // boxes (+2C)
    constexpr uint32_t kScripts = 0x2C0000;
    constexpr uint32_t kTurned = 0x02, kShown = 0x04, kWho = 0x1B, kStep = 0x1E, kStepFor = 0x20, kBlinks = 0xF2;
    // The stage (102266), as the match is set up (0117F4)
    constexpr uint32_t kStage = 0x102266, kStageKept = 0x0117F8;
    constexpr int kPerList = 0x100;

    struct Step {
        uint32_t at = 0;
        int time = 0;
        uint32_t picture = 0; // (and how it is turned)
        bool Same(const Step &o) const { return picture == o.picture; }
    };
    using Shown = model::Shown<Step>;
    uint32_t ScriptOf(const Board &b, int character, int, int index) {
        const uint32_t list = kScripts + 2 + 2 * static_cast<uint32_t>(RomWord(b, kScripts + 2 * static_cast<uint32_t>(character)) & 0xFFFF);
        const uint32_t first = static_cast<uint32_t>(RomWord(b, list) & 0xFFFF); // (the list goes on to the first script)
        return 2 * static_cast<uint32_t>(index) < first ? list + static_cast<uint32_t>(RomWord(b, list + 2 * static_cast<uint32_t>(index)) & 0xFFFF) : 0;
    }
    Shown Expand(const Board &b, int, uint32_t at) {
        Shown s;
        for (at += 8; s.steps.size() < 0x80; at += 8) {
            s.steps.push_back({at, std::clamp(static_cast<int>(Rom(b, at + 4)), 1, 250), static_cast<uint32_t>(Rom(b, at + 1)) << 16 | static_cast<uint32_t>(RomWord(b, at + 2) & 0xFFFF)});
            if (!Rom(b, at)) {
                break;
            }
        }
        model::EndIfHeld(s);
        // (picture 0 is none: 00844E)
        return std::any_of(s.steps.begin(), s.steps.end(), [](const Step &step) { return (step.picture & 0xFFFF) != 0; }) ? s : Shown{};
    }
    using States = model::Scripts<Step, ScriptOf, Expand, 1, kPerList>;

    // What the viewer wants, for the hooks: good only until the frame after the one it was asked in
    struct Wanted {
        uint64_t chosen = 0, viewed = 0; // the frames after which
        int stage = 0, character = 0;
        uint32_t frame = 0;
        bool shadow = false;
    } g_wanted;
    // The stage chosen in place of the first fighter's own
    bool SetStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.chosen) {
            return false;
        }
        fight::SetWord(b, kStage, static_cast<uint16_t>(g_wanted.stage));
        c.pc = kStageKept;
        return true;
    }
    // A fighter's picture this frame, the standing one's looked up (020BF4): the first's as chosen, the second's with no boxes
    bool Animate(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t at = c.a[0] & 0xFFFFFF;
        if (b.frame > g_wanted.viewed) {
            return false;
        }
        if (at == At(1)) {
            fight::SetWord(b, at + kPicture, 0);
        } else if (at == At(0) && g_wanted.frame) {
            const uint32_t step = States::StepOf(b, g_wanted.character, g_wanted.frame).at;
            fight::SetByte(b, at + kTurned, Rom(b, step + 1));
            fight::SetWord(b, at + kShown, static_cast<uint16_t>(RomWord(b, step + 2)));
            fight::SetWord(b, at + kPicture, static_cast<uint16_t>(RomWord(b, step + 6)));
        }
        return false;
    }
    // A fighter's shadow or likeness on the floor, on the stages that make them so (A0, of the fighter A1): none of the
    // second's, nor of the first's with the viewer's larger sizes
    bool OnFloor(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed || ((c.a[1] & 0xFFFFFF) == At(0) && g_wanted.shadow)) {
            return false;
        }
        fight::SetWord(b, (c.a[0] & 0xFFFFFF) + kShown, 0);
        Return(c);
        return true;
    }
    void Stand(Board &b, uint32_t at, int x) {
        fight::SetWord(b, at + kX, static_cast<uint16_t>(x));
        fight::SetWord(b, at + kY, kGround);
        fight::SetWord(b, at + kDoing, 0);
        fight::SetByte(b, at + kStep, 0);
        fight::SetWord(b, at + kStepFor, 0);
    }
    void ShowFrame(Board &b, int character, uint32_t frame) {
        static int place = 0;
        if (!frame) {
            if (g_wanted.frame) {
                Stand(b, At(0), place);
            }
        } else {
            if (!g_wanted.frame) {
                place = fight::Word(b, At(0) + kX);
            }
            Stand(b, At(0), place);
        }
        g_wanted.frame = frame;
        g_wanted.character = character;
    }
    void Keep(Board &b, bool shadow) {
        g_wanted.viewed = b.frame + 1;
        g_wanted.shadow = shadow;
        fight::SetByte(b, At(1) + kBlinks, 0x60); // (not drawn: 0082E0)
        Stand(b, At(1), fight::Word(b, At(0) + kX) + 8);
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Billy", "Billy, transformed", "Jimmy", "Jimmy, transformed", "Marian", "Abobo", "Amon", "Eddie", "Rebecca", "Dulton", "Cheng-Fu",
                            "Burnov", "Duke", "Shuko"};
            // (whose each is: 011800)
            m.stages = {"Billy's", "Marian's", "Amon's", "Jimmy's", "Duke's", "Rebecca's", "Cheng-Fu's", "Abobo's", "Eddie's", "Shuko's", "Dulton's", "Burnov's"};
            m.choose = [](Board &b, int character, int stage) {
                if ((fight::Byte(b, kChosen) & fight::Byte(b, kChosen + 1) & 0x40) != 0) {
                    fight::SetByte(b, At(0) + kWho, static_cast<uint8_t>(character));
                    g_wanted.stage = stage;
                    g_wanted.chosen = b.frame + 1;
                }
            };
            m.ready = Fighting;
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                fight::SetWord(b, At(0) + kX, 0x140);
                fight::SetByte(b, At(0) + kState, static_cast<uint8_t>(fight::Byte(b, At(0) + kState) & ~0x20));
            };
            m.keep = Keep;
            States::Fill(m);
            m.showFrame = ShowFrame;
            // (FE: the shadow, a part of the fighter's picture)
            m.kind = [](uint8_t palette) {
                return palette >= 0x10 && palette < 0x20 ? NeoVideo::Parts::Model : palette == 0xFE && !g_wanted.shadow ? NeoVideo::Parts::Neither : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                x = ScreenX(b, At(0));
                y = static_cast<int>(GroundY(b));
            };
            return m;
        }();
        return d;
    }

    // The characters' colours: everyone's on the board all the time, the sets from 10, 20, 50 and 60 on
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c = colours::Standing<doubledr::kColourParts,
            [](uint8_t palette, [[maybe_unused]] int set) { return static_cast<uint8_t>(palette + 0x10 * set + (set > 1 ? 0x20 : 0)); },
            [](uint8_t palette) { return 0x01C000 + 32u * palette; }>({"A", "B", "C", "D"});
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
            // (30 to 3F, and from 70 on, but for the shadows' FE; the fighters' are 10 to 1F)
            t.scenery = [](int, uint8_t palette) { return (palette >= 0x70 && palette != 0xFE) || (palette >= 0x30 && palette < 0x40); };
            t.fighter = [](int, uint8_t palette) { return palette >= 0x10 && palette < 0x20; };
            // (the middle of the picture, from 160 to 480 of a stage 640 wide)
            t.camera = [](const Board &b, guest::Camera &c) {
                c = {fight::Word(b, kCamera) - kMiddle, 0, 320, std::max(0, -fight::Word(b, kUp) - fight::Word(b, kUpToo))};
            };
            t.aim = [](Board &b, int x, int) {
                for (int p = 0; p < 2; p++) {
                    fight::SetWord(b, At(p) + kX, static_cast<uint16_t>(x + kMiddle + (p ? 40 : -40)));
                }
            };
            t.floor = kGroundOnScreen;
            t.tunes = {0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE6, 0xE9, 0xEA};
            return t;
        }();
        f.stages = &stages;
        f.fighting = Fighting;
        f.selectAfterJoin = 1480; // (its How to play, then the select screen)
        f.selectClock = 0x105BA1;
        f.chosen = [](const Board &b, int p) { return (fight::Byte(b, kChosen + static_cast<uint32_t>(p)) & 0x40) != 0; };
        f.round = [](const Board &b) { return fight::Word(b, kRoundsBefore) + 1; };
        f.screenX = [](const Board &b, int p) { return static_cast<int>(static_cast<float>(ScreenX(b, At(p)) - kMiddle) * Scale(b)) + kMiddle; };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, At(p) + kY) < kGround; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, At(p) + kState) & 0x20) == 0; };
        f.life = [](const Board &b, int p) { return kLifeFull - fight::Word(b, At(p) + kDamage); };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, At(p) + kDamage, static_cast<uint16_t>(kLifeFull - life)); };
        f.lifeFull = kLifeFull;
        f.fillPower = [](Board &b, int p) { fight::SetWord(b, At(p) + kCharge, kLifeFull); };
        f.clockValue = [](const Board &b) { return static_cast<int>(fight::Byte(b, kClock)); };
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kClock) != 0xFF) {
                fight::SetByte(b, kClock, 0x99);
            }
        };
        f.act = [](const Board &b, int p) {
            const int doing = fight::Word(b, At(p) + kDoing);
            return fight::Byte(b, At(p) + kAttacks) & 0x08 ? fight::Act::Busy
                   : doing < 0x2E                          ? fight::Act::Free
                   : doing < 0x32                          ? fight::Act::Guard
                   : doing < 0x58                          ? fight::Act::Hit
                                                           : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) {
            fight::SetByte(b, At(p) + kComputer, 0);
            fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1);
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotAttack;
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            if (Scale(b) >= 1.0f) {
                return false;
            }
            z.scale = Scale(b);
            z.x = kMiddle;
            z.y = GroundY(b);
            return true;
        };
        f.strip = {1, 40};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                // The zoom wanted in D0: the stage shown at (256 - it) / 256, 320 pixels of it at 0 and all its 640 at 128.
                // The wider picture has as much in it zoomed out less, and all of it at 93
                AddHook(0x00E222, "wide zoom", [](M68K &c) {
                    if (fight::WideArena(static_cast<Board &>(c.bus))) {
                        const int zoom = 256 - (256 - static_cast<int>(c.d[0] & 0xFFFF)) * NeoVideo::kWideWidth / NeoVideo::kWidth;
                        c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(std::clamp(zoom, 0, 93));
                    }
                    return false;
                });
                AddHook(0x0117EA, "stage chosen", SetStage);
                AddHook(0x00E4AC, "likeness on the floor", OnFloor);
                AddHook(0x020BF4, "picture chosen", Animate);
                AddHook(kBoxTest, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        // (its own driver: a number up to EF is a sound, from F0 a command and its parameter)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0xDD, 0xEE, 0x00};
        g.soundtrack.prefixFrom = 0xF0;
        g.soundtrack.prefixFadeCmd = 0xF5;
        g.soundtrack.prefixEndCmd = 0xF0;
        g.soundtrack.noopZero = true;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
