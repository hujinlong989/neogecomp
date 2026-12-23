// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Fatal Fury: King of Fighters. Addresses checked in two-player RAM traces and against the
// program's tests. Leads: Dammit's Garou hitbox viewer and peon2's training mode.
// Two human slots and one CPU slot. Each collision list begins with a count.
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/fatfury_wide.h"
#include "ngcd.h"

#include <algorithm>

namespace neogecomp {
namespace {
    using namespace fight;
    constexpr uint32_t kP1 = 0x100300, kCPU = 0x100500, kStage = 0x104100, kCamera = 0x104120, kCameraEnd = 315;
    constexpr uint32_t kRound = 0x100025, kPhase = 0x1042D3, kClock = 0x1042F3;

    // In arcade play the human slot on the other side stays empty. Keep following
    // the CPU slot even after replay takeover assigns it to the other pad.
    uint32_t Block(const Board &b, int p) {
        const auto slot = kP1 + p * 0x100;
        return Byte(b, slot + 0x1D) ? slot : kCPU;
    }
    uint32_t LongAt(const Board &b, uint32_t a) {
        return static_cast<uint32_t>(Word(b, a)) << 16 | (Word(b, a + 2) & 0xFFFF);
    }
    int X(const Board &b, uint32_t obj) {
        return Word(b, obj + 0x20) - Word(b, kStage + 0x20);
    }
    int Y(const Board &b, uint32_t obj) {
        return 224 - Word(b, obj + 0x24) - Word(b, obj + 0x28) - Word(b, kStage + 0x28);
    }
    bool FightingNow(const Board &b) {
        return GameRunning(b, kP1) && Byte(b, kPhase) == 8 &&
               (Byte(b, kP1 + 0x1D) == 1 || Byte(b, kP1 + 0x11D) == 2);
    }

    int Read(const Board &b, uint32_t a) {
        if (a >= b.program.size() || a + 1 >= b.program.size()) return 0;
        return static_cast<int16_t>((b.program[a] << 8) | b.program[a + 1]);
    }
    void Object(const Board &b, uint32_t obj, int owner, bool shot, std::vector<HitBox> &out) {
        const uint32_t list = LongAt(b, obj + 0xB2) & 0xFFFFFF;
        if (!list || (shot && Read(b, list + 2) == 6)) return; // background obstacle
        const int count = std::min(16, Read(b, list));
        const int scale = Byte(b, obj + 0x4B) + 1;
        const int flip = Byte(b, obj + 0x47) & 1 ? -1 : 1;
        const float x = X(b, obj), y = Y(b, obj);
        for (int i = 0; i < count; ++i) {
            const uint32_t a = list + 2 + 10 * i;
            if (a + 9 >= b.program.size()) break;
            const int id = Read(b, a);
            HitBox::Kind kind;
            if (id == 0) kind = shot ? HitBox::ShotHurt : HitBox::Hurt;
            else if (id == 1 && !shot) kind = HitBox::Push;
            else if (id == 2 || id == 3) kind = HitBox::Guard;
            else if (id >= 4 && (Byte(b, obj + 0x36) & 0x40)) kind = shot ? HitBox::ShotAttack : HitBox::Attack;
            else continue;
            auto offset = [&](int n) { return (Read(b, a + n) * scale) >> 8; };
            const float l = x + flip * offset(2), r = x + flip * offset(4);
            const float t = y - offset(6), bot = y - offset(8);
            out.push_back({std::min(l, r), std::min(t, bot), std::max(l, r), std::max(t, bot),
                           kind, static_cast<uint8_t>(owner)});
        }
    }

    // Only the frames on which the move checks a throw. Keep the test with the
    // picture it belongs to, even when a successful throw changes the animation.
    struct ThrowTest {
        const Board *board = nullptr;
        uint64_t frame = 0;
        HitBox box{};
    };
    ThrowTest tests[2][3];

    bool Throw(M68K &c) {
        auto &b = static_cast<Board &>(c.bus);
        const uint32_t obj = c.a[4];
        if (!FightingNow(b) || (obj != Block(b, 0) && obj != Block(b, 1))) return false;
        const uint32_t sp = c.a[7] & 0xFFFFFF;
        if (sp < 0x100000 || sp > 0x10FFFC || LongAt(b, sp) != 0x755E) return false;
        const int reach = Read(b, c.a[0] & 0xFFFFFF);
        if (reach <= 0 || reach > 320) return false;
        const int p = obj == Block(b, 0) ? 0 : 1;
        const float x = X(b, obj), y = Y(b, obj);
        const float far = x + (Byte(b, obj + 0x47) & 1 ? reach : -reach);
        tests[p][(b.frame + 1) % 3] = {&b, b.frame + 1,
            {std::min(x, far), y - 4, std::max(x, far), y + 4, HitBox::Throw, static_cast<uint8_t>(p)}};
        return false;
    }

    // D0 is where a fighter is on the screen, for the camera, which takes its low 14 bits: left of the screen would be far
    // to the right
    bool CameraSees(M68K &c) {
        if (WideArena(static_cast<Board &>(c.bus)) && (c.d[0] & 0x8000)) {
            c.d[0] &= 0xFFFF0000;
        }
        return false;
    }

    fight::Facts GameFacts() {
        fight::Facts f;
        f.selectAfterJoin = 290;
        f.selecting = [](const Board &b) { return Byte(b, kPhase) == 4; };
        f.chosen = [](const Board &b, int p) { return (Byte(b, 0x10A02C + 2 * p) & 0x80) != 0; };
        f.fighting = FightingNow;
        f.round = [](const Board &b) { return 1 + Byte(b, kRound); };
        f.screenX = [](const Board &b, int p) { return X(b, Block(b, p)); };
        f.airborne = [](const Board &b, int p) { return Word(b, Block(b, p) + 0x28) > 0; };
        f.facingRight = [](const Board &b, int p) { return (Byte(b, Block(b, p) + 0x47) & 1) != 0; };
        f.lifeFull = 0x60;
        f.life = [](const Board &b, int p) {
            const int hp = Byte(b, Block(b, p) + 0xB9);
            return hp == 0xFF ? 0 : hp;
        };
        f.setLife = [](Board &b, int p, int hp) {
            // B9 is the target. B8 is the life bar that counts down to it.
            SetByte(b, Block(b, p) + 0xB8, static_cast<uint8_t>(hp));
            SetByte(b, Block(b, p) + 0xB9, static_cast<uint8_t>(hp));
        };
        f.clockValue = [](const Board &b) { return Word(b, kClock) & 0xFFFF; };
        f.holdClock = [](Board &b) {
            // Let the subsecond counter move for the training reset point.
            if (Byte(b, kClock + 1) == 1) SetByte(b, kClock + 1, 0x1E);
        };
        f.act = [](const Board &b, int p) {
            const uint32_t obj = Block(b, p);
            const auto task = LongAt(b, obj);
            if (task == 0x6F74) return Act::Free;
            if (task == 0x978E || (task == 0x87BE && Byte(b, obj + 0xBB))) return Act::Guard;
            if (task == 0x44EA || (task >= 0x87BE && task < 0x8FB4)) return Act::Hit;
            return Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) {
            SetByte(b, Block(b, p) + 0x1D, static_cast<uint8_t>(p + 1));
        };
        f.boxes = [](const Board &b, std::vector<HitBox> &out) {
            for (int p = 0; p < 2; ++p) {
                Object(b, Block(b, p), p, false, out);
                const auto &test = tests[p][b.frame % 3];
                if (test.board == &b && test.frame == b.frame) out.push_back(test.box);
            }
            uint32_t obj = kCPU;
            for (int i = 0; i < 32; ++i) {
                obj = 0x100100 + (Word(b, obj + 4) & 0xFFFF);
                if (obj < 0x100600 || obj > 0x104000) break;
                Object(b, obj, Byte(b, obj + 0x1D) == 2, true, out);
            }
        };
        f.boxKinds = 1u << HitBox::Push | 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Guard |
                     1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack | 1u << HitBox::Throw;
        f.stageAtPicture = true;
        f.stageColumns = fight::FuryFirstStage<kStage, kCamera, kCameraEnd>;
        f.start = [](Board &) {
            static bool added = false;
            if (added) return;
            added = true;
            AddHook(0x003FBC, "wide left wall", fight::FuryWall<kCamera, false, kCameraEnd, 1, 1>);
            AddHook(0x003FD6, "wide right wall", fight::FuryWall<kCamera, true, kCameraEnd, 1, 1>);
            AddHook(0x005F72, "wide left wall", fight::FuryWall<kCamera, false, kCameraEnd, 1>);
            AddHook(0x005FAC, "wide camera", CameraSees);
            AddHook(0x005F90, "wide right wall", fight::FuryWall<kCamera, true, kCameraEnd, 1>);
            AddHook(0x003ABE, "object contact", fight::BoxesTested);
            AddHook(0x009A9A, "throw reach", Throw);
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(GameFacts());
        // SNK command table at 52A6, indexed from 00. Voice and effect commands
        // consume parameter bytes which may themselves look like song numbers.
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x52A6, 0x00, 0, 0, 0x20, 0x0A};
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        g.soundtrack.paramCmds = (1u << 0x0E) | (1u << 0x14) | (1u << 0x15) | 0x7F000000u;
        return g;
    }();
    return game;
}
} // namespace neogecomp
