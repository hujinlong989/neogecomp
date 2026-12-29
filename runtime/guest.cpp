// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#include "guest.h"

#include "fight.h"
#include "model.h"
#include "native68k.h"
#include "romset.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

namespace neogecomp {

namespace guest {

namespace {
    constexpr const char *kPage = "Stage", *kGameFeature = "guest_game", *kFeature = "guest_stage", *kMusicFeature = "guest_stage_music";
    constexpr int kOwn = 0, kRandom = 1, kFirst = 2; // (the Stages from row's choices: this game, any, then each)
    constexpr int kWayMost = 60 * 240;               // (frames a guest is given to get to its round)
    constexpr int kArrivedFor = 90;                  // (its round's call over)
    constexpr int kStep = 12;                        // (the most its camera is asked to move in a frame: its columns are put up as it goes)
    constexpr int kSelectSlot = Board::kViewerSlot, kRoundSlot = 0; // (Board::KeepNow's places)
    constexpr uint32_t kNoFight = 300;               // (a fight's tune is asked for this long before its fight, at most)
    constexpr int kBlock = 8;                        // (frames of sound kept at most, waiting to be taken)

    struct Stage {
        int game = 0, number = 0; // (which guest; its stage, in its description's order)
    };
    struct Known {
        std::string id, name;
        std::string config; // (its game.cfg)
        std::string set;    // (its ROM set's name)
        fight::Facts facts;
        HookTable hooks{}; // (what its game's own sources do for the wider picture)
    };
    std::vector<Known> g_known;
    std::vector<Stage> g_stages; // the Stage row's, from 1 on (0: any of the game's)
    fight::Facts g_host;
    bool g_checking = false;
    size_t g_gameAt = 0, g_at = 0, g_musicAt = 0;
    bool g_registered = false;
    std::vector<std::pair<std::string, std::string>> g_sets;
    std::vector<std::string> g_folders;
    std::vector<bool> g_bad; // (a guest whose set is not there, or that did not get to its round)

    // --- the guest's board, and the thread it runs on ---
    // Asked for one thing at a time: a stage's round made (from the power on, or from its select screen as kept), or a frame
    struct Runner {
        std::thread thread;
        std::mutex lock;
        std::condition_variable wake, done;
        enum class Job { None, Make, Frame, Quit } job = Job::None;
        bool busy = false;
        std::atomic<bool> stop{false}; // (what is being made is not wanted any more)

        // (the runner's while it is busy, the game's thread's otherwise)
        std::unique_ptr<Board> board;
        int game = -1, stage = -1; // (what the board is on; stage -1: not got there)
        Stage making;
        bool made = false, fresh = false; // (its round is there; and it has not been shown yet)
        int aimX = 0, aimUp = 0;
        bool allTheWay = false; // (Stages::allTheWay, and the picture is a wide one)
        Camera before; // (the camera of the picture its last frame drew)
        std::vector<int16_t> sound;
        ~Runner() {
            if (thread.joinable()) {
                stop = true;
                Ask(Job::Quit);
                thread.join();
            }
        }
        void Wait() {
            std::unique_lock<std::mutex> hold(lock);
            done.wait(hold, [this] { return !busy; });
        }
        bool Busy() {
            std::lock_guard<std::mutex> hold(lock);
            return busy;
        }
        void Ask(Job what) {
            Wait();
            {
                std::lock_guard<std::mutex> hold(lock);
                job = what;
                busy = true;
            }
            if (!thread.joinable()) {
                thread = std::thread([this] { Loop(); });
            }
            wake.notify_one();
        }
        void Loop();
    } g_runner;

    // Where a game's set is: the one given for it, or in one of the folders to look in ("": nowhere. Not what is in it: that
    // is seen as it is loaded)
    std::string PathOf(const Known &k) {
        std::error_code error;
        for (const auto &[id, path] : g_sets) {
            if (id == k.id && std::filesystem::exists(std::filesystem::path(path), error)) {
                return path;
            }
        }
        for (const std::string &folder : g_folders) {
            const std::filesystem::path place(folder);
            if (std::filesystem::exists(place / (k.set + ".zip"), error) || std::filesystem::exists(place / (k.set + ".7z"), error) ||
                std::filesystem::is_directory(place / k.set, error)) {
                return folder;
            }
        }
        return "";
    }

    // What its fighters' tools do for it each frame: the clock and life held, so the round goes on
    void HoldRound(const fight::Facts &f, Board &b) {
        for (int p = 0; p < 2 && f.setLife; p++) {
            f.setLife(b, p, f.lifeFull);
        }
        if (f.holdClock) {
            f.holdClock(b);
        }
    }

    // A guest's round on a stage, reached as Start training and the model viewer reach theirs (runtime/fight.cpp, Unseen):
    // Start for both, the wait for the first choice, then the first button for both while the stage is written where the
    // game keeps its choice. The select screen is kept, for its next stage
    bool Make(Runner &r) {
        const Known &k = g_known[static_cast<size_t>(r.making.game)];
        const fight::Facts &f = k.facts;
        const model::Description &d = *f.model;
        r.made = false;
        r.stage = -1;
        if (r.game != r.making.game || !r.board) {
            r.board.reset(); // (its memory first)
            r.game = -1;
            GameConfig config;
            ParseGameConfig(k.config, config);
            auto board = std::make_unique<Board>();
            std::string error;
            if (!LoadSet(PathOf(k), config, *board, error)) {
                fprintf(stderr, "stage: %s: %s\n", k.name.c_str(), error.c_str());
                return false;
            }
            board->cpu.hooks = false;
            HookTable &hooks = g_known[static_cast<size_t>(r.making.game)].hooks;
            if (f.start && hooks.hooks.empty()) {
                PictureHooks(hooks, [&] { f.start(*board); });
            }
            board->cpu.otherHooks = &hooks;
            board->guest = true;
            board->cpu.nativeImages &= ~5u; // (the program's translated code is the game's own, not this one's)
            board->mode = M68K::Mode::Native; // (the BIOS's code is translated, if the program's is; the cartridge's is not)
            board->sound.z80Mode = Z80::Mode::Interpreter;
            board->dips &= ~0x40u; // (free play)
            r.board = std::move(board);
            r.game = r.making.game;
        }
        Board &b = *r.board;
        b.noPicture = true;
        b.video.stage = {};
        const auto run = [&](uint32_t one, uint32_t two, uint32_t system) {
            b.inputs[0] = one;
            b.inputs[1] = two;
            b.system = system;
            b.RunFrame();
            b.SoundOut().clear();
        };
        if (b.HasKept(kSelectSlot)) {
            b.PutBack(kSelectSlot);
        } else {
            uint32_t joined = 0;
            for (int n = 1;; n++) {
                if (r.stop || n > kWayMost) {
                    r.game = -1;
                    return false;
                }
                const bool one = b.l.cartVectors && b.ram[0xFDB6] == 1, two = b.l.cartVectors && b.ram[0xFDB7] == 1;
                uint32_t system = 0;
                if (joined || (one && two)) {
                    if (++joined > static_cast<uint32_t>(f.selectAfterJoin)) {
                        break;
                    }
                } else if (b.l.cartVectors && n % 10 < 4) {
                    system = f.joinTogether ? kSysStart1 | kSysStart2 : !one ? kSysStart1 : kSysStart2;
                }
                run(0, 0, system);
            }
            b.KeepNow(true, kSelectSlot);
        }
        int ready = 0;
        for (int n = 0; ready <= kArrivedFor; n++) {
            if (r.stop || n > kWayMost) {
                return false;
            }
            uint32_t held = 0;
            if (!ready && (!d.ready(b) || (f.stages->begun && !f.stages->begun(b)))) {
                d.choose(b, 0, r.making.number);
                const int at = n % 40;
                held = at < d.press ? static_cast<uint32_t>(kInButton1) : d.walk && at >= 20 && at < 26 ? static_cast<uint32_t>(kInDown) : 0u;
            } else {
                ready++;
                HoldRound(f, b);
                // (its fighters stood where its camera is to be when it is first shown: one that moves out as they part is in)
                if (ready > 1) {
                    Camera c;
                    f.stages->camera(b, c);
                    f.stages->aim(b, c.x + std::clamp((c.left + c.right) / 2 - c.x, -kStep, kStep), 0);
                }
            }
            run(held, held, 0);
        }
        b.KeepNow(true, kRoundSlot);
        r.stage = r.making.number;
        b.noPicture = false;
        r.fresh = true;
        return true;
    }

    // (Stages::allTheWay: the camera for the wide picture's left edge to be at `x`, and the edge as the camera is at `x`)
    int CameraFor(const Camera &c, int x) {
        const int room = c.right - c.left, seen = room - 2 * NeoVideo::kMargin;
        return seen > 0 ? c.left + (x - c.left) * room / seen : c.left + room / 2;
    }
    int EdgeAt(const Camera &c, int x) {
        const int room = c.right - c.left, seen = room - 2 * NeoVideo::kMargin;
        return seen > 0 ? c.left + (x - c.left) * seen / room : c.left + room / 2 - NeoVideo::kWideWidth / 2 + NeoVideo::kWidth / 2;
    }

    // The first of its fighters' sprites in the list, as the picture about to be drawn has them
    int FirstFighter(const Stages &s, const Board &b) {
        const uint16_t *v = b.video.s.vram;
        bool on = false, mirrored = false;
        for (int n = 1; s.fighter && n < 381; n++) {
            on = (v[0x8200 + n] & 0x40) ? on : (v[0x8200 + n] & 0x3F) != 0;
            if (!(v[0x8200 + n] & 0x40)) {
                // (from under the ground's line on: their reflection in a wet floor, between the stage's planes)
                const int top = (496 - (v[0x8200 + n] >> 7)) & 511;
                mirrored = top > 204 && top < 400;
            }
            if (on && !mirrored && s.fighter(n, static_cast<uint8_t>(v[n * 64 + 1] >> 8)) && !s.scenery(n, static_cast<uint8_t>(v[n * 64 + 1] >> 8))) {
                return n;
            }
        }
        return 0x1000;
    }

    void Frame(Runner &r) {
        const fight::Facts &f = g_known[static_cast<size_t>(r.game)].facts;
        const Stages &s = *f.stages;
        Board &b = *r.board;
        if (r.fresh) {
            b.PutBack(kRoundSlot);
            r.fresh = false;
        }
        HoldRound(f, b);
        s.camera(b, r.before);
        s.aim(b, r.before.x + std::clamp(r.aimX - r.before.x, -kStep, kStep), r.aimUp);
        b.video.stage.is = s.scenery;
        b.video.stage.only = true;
        b.video.stage.frontFrom = FirstFighter(s, b);
        b.video.strip = f.strip;
        b.video.Wide(true);
        static thread_local const fight::Facts *facts;
        static constexpr int kNoEdge = 0x10000;
        static thread_local int edge;
        edge = r.allTheWay ? EdgeAt(r.before, r.before.x) - r.before.x : kNoEdge;
        facts = &f;
        const auto scenery = [](void *of) {
            Board &board = *static_cast<Board *>(of);
            board.video.extra.clear();
            board.video.layers.clear();
            board.video.ringCount = 0;
            board.video.viewLeft = -NeoVideo::kMargin;
            if (facts->stageColumns) {
                facts->stageColumns(board);
                std::stable_sort(board.video.layers.begin(), board.video.layers.end(), [](const auto &one, const auto &two) { return one.first < two.first; });
            }
            if (edge != kNoEdge) {
                board.video.viewLeft = edge;
            }
        };
        b.video.beforeScene = nullptr;
        if (f.stageAtPicture) {
            b.video.beforeScene = scenery;
            b.video.beforeSceneOf = &b;
        } else {
            scenery(&b);
        }
        b.inputs[0] = b.inputs[1] = b.system = 0;
        b.RunFrame();
        std::vector<int16_t> &out = b.SoundOut();
        r.sound.insert(r.sound.end(), out.begin(), out.end());
        const size_t most = out.size() * kBlock;
        if (r.sound.size() > most) {
            r.sound.erase(r.sound.begin(), r.sound.end() - static_cast<std::ptrdiff_t>(most));
        }
        out.clear();
    }

    void Runner::Loop() {
        std::unique_lock<std::mutex> hold(lock);
        for (;;) {
            wake.wait(hold, [this] { return job != Job::None; });
            const Job now = job;
            job = Job::None;
            hold.unlock();
            if (now == Job::Make) {
                made = Make(*this);
            } else if (now == Job::Frame) {
                Frame(*this);
            }
            hold.lock();
            busy = false;
            done.notify_all();
            if (now == Job::Quit) {
                return;
            }
        }
    }

    // --- the game's side ---
    struct Now {
        int wanted = 0;         // (the stage wanted, its place in g_stages + 1; 0 the game's own)
        int picked = 0;         // (one at random: the one picked, for this match)
        bool making = false;    // (a round asked for is not there yet)
        bool shown = false;     // (the game's stage is another's now)
        uint64_t frame = 0;     // (the game's frame a guest's was last run for)
        int again = 0;          // (frames in a row that were run before: the game went back)
        Camera camera;          // (the game's, of the picture about to be drawn)
        uint64_t cameraOf = 0;  // (the board's frame count as it was read)
        int slid = 0;           // (a stage without ends: the middle of the way its camera has, wherever that is by now)
        int viewLeft = -NeoVideo::kMargin; // (NeoVideo::viewLeft, as the last picture had it)
        bool outside = true;    // (no stage has been on show since the last)
        int from = 0;           // (the Stages from row, as the one picked was picked for it)
        uint32_t random = 0x9E3779B9;
    } g;
    struct Checked {
        uint64_t shown = 0, off = 0, blank = 0, gone = 0, tinted = 0;
        int most = 0, run = 0, longest = 0, mostDown = 0;
    } g_check;

    // What the game does to its own stage, which is not on show (NeoVideo::Stage::gone and tinted): how much of the picture it
    // covers, and its palettes against what they are when nothing happens, learnt as the fight goes on
    struct HostStage {
        static constexpr int kPicture = NeoVideo::kWidth * NeoVideo::kHeight;
        static constexpr int kSettled = 20; // (frames a palette stays the same before it is taken for the usual one ...)
        static constexpr int kChanged = 300; // (... and another in its place: longer than any flash, a stage at dusk say)
        struct Palette {
            uint16_t usual[16], last[16];
            int held;
            bool seen, settled;
        };
        Palette palettes[256] = {};
        int area[256] = {}; // (the picture's pixels under each palette's tiles, seen or not)
        int covered = 0, most = 0;

        void Look(const Board &b) {
            std::fill(std::begin(area), std::end(area), 0);
            covered = 0;
            const uint16_t *v = b.video.s.vram;
            int x = 0, y = 0, rows = 0, tall = 0, wide = 0;
            for (int n = 1; n < 381; n++) {
                const uint16_t scb2 = v[0x8000 + n], scb3 = v[0x8200 + n];
                if (scb3 & 0x40) {
                    x += wide;
                } else {
                    x = v[0x8400 + n] >> 7;
                    y = 496 - (scb3 >> 7);
                    rows = std::min(scb3 & 0x3F, 32);
                    tall = std::max(1, ((scb2 & 0xFF) + 1) / 16);
                }
                wide = (scb2 >> 8 & 15) + 1;
                const int across = Within(x, wide, NeoVideo::kWidth);
                for (int row = 0; across && row < rows; row++) {
                    const uint8_t palette = static_cast<uint8_t>(v[n * 64 + row * 2 + 1] >> 8);
                    if (const int down = Within(y + row * tall, tall, NeoVideo::kHeight); down && g_host.stages->scenery(n, palette)) {
                        area[palette] += across * down;
                        covered += across * down;
                    }
                }
            }
        }
        // (how much of `size` from `at` on, in the hardware's 512 around, is in the picture)
        static int Within(int at, int size, int picture) {
            at &= 511;
            at -= at >= 512 - 16 ? 512 : 0;
            return std::max(0, std::min(picture, at + size) - std::max(0, at));
        }
        // Once for each new frame of the game's
        void Learn(const Board &b) {
            Look(b);
            most = std::max(most, covered);
            const uint16_t *now = b.video.s.palette[b.video.s.paletteBank];
            for (int n = 0; n < 256; n++) {
                if (!area[n]) {
                    continue;
                }
                Palette &p = palettes[n];
                const uint16_t *c = now + n * 16;
                p.held = p.seen && std::equal(c + 1, c + 16, p.last + 1) ? p.held + 1 : 0;
                p.seen = true;
                std::copy_n(c, 16, p.last);
                if (p.held >= (p.settled ? kChanged : kSettled)) {
                    p.settled = true;
                    std::copy_n(c, 16, p.usual);
                }
            }
        }
        // For the picture about to be shown
        void Judge(const Board &b, NeoVideo::Stage &s) {
            Look(b);
            s.gone = most >= kPicture / 2 && covered < kPicture / 20;
            s.tinted = !s.gone && Tint(b.video.s.palette[b.video.s.paletteBank], s.tint);
        }

    private:
        static float Level(uint16_t c, int part) {
            return static_cast<float>(((c >> (8 - 4 * part)) & 15) << 1 | ((c >> (14 - part)) & 1));
        }
        // As NeoVideo::Repaint has a palette's fade or flash, of the whole stage: one scale for red, green and blue and something
        // added to each, the best by least squares. Not where only some of it changed (lights, water), or it is no such change
        bool Tint(const uint16_t *now, uint8_t (&tint)[3][256]) const {
            int known = 0, changed = 0;
            for (int n = 0; n < 256; n++) {
                if (area[n] && palettes[n].settled) {
                    known += area[n];
                    changed += std::equal(now + n * 16 + 1, now + n * 16 + 16, palettes[n].usual + 1) ? 0 : area[n];
                }
            }
            if (known * 5 < covered * 2 || changed * 5 < known * 3 || !known) {
                return false;
            }
            const auto each = [&](auto what) {
                for (int n = 0; n < 256; n++) {
                    for (int k = 1; k < 16 && area[n] && palettes[n].settled; k++) {
                        for (int part = 0; part < 3; part++) {
                            what(part, Level(palettes[n].usual[k], part), Level(now[n * 16 + k], part), static_cast<float>(area[n]) / static_cast<float>(known) / 15);
                        }
                    }
                }
            };
            float usual[3] = {}, is[3] = {}, both = 0, square = 0, off = 0, moved = 0;
            each([&](int part, float u, float i, float weight) {
                usual[part] += u * weight;
                is[part] += i * weight;
            });
            each([&](int part, float u, float i, float weight) {
                both += (u - usual[part]) * (i - is[part]) * weight;
                square += (u - usual[part]) * (u - usual[part]) * weight;
            });
            const float scale = square > 0 ? std::clamp(both / square, -1.0f, 2.0f) : 0;
            const auto made = [&](int part, float level) { return std::clamp(is[part] + scale * (level - usual[part]), 0.0f, 31.0f); };
            each([&](int part, float u, float i, float weight) {
                off += std::abs(made(part, u) - i) * weight / 3;
                moved += std::abs(i - u) * weight / 3;
            });
            constexpr float kFar = 2.5f, kLittle = 1.5f; // (levels, of 32)
            if (off > kFar || moved < kLittle) {
                return false;
            }
            for (int part = 0; part < 3; part++) {
                for (int c = 0; c < 256; c++) {
                    tint[part][c] = static_cast<uint8_t>(made(part, static_cast<float>(c) * 31 / 255) * 255 / 31 + 0.5f);
                }
            }
            return true;
        }
    } g_hostStage;

    int Value(const std::vector<int> &values, size_t at) {
        return at < values.size() ? values[at] : 0;
    }
    // (`from`: the Stages from row's)
    int Pick(int from) {
        std::vector<int> can;
        for (size_t n = 0; n < g_stages.size(); n++) {
            if (!g_bad[static_cast<size_t>(g_stages[n].game)] && (from == kRandom || g_stages[n].game == from - kFirst)) {
                can.push_back(static_cast<int>(n) + 1);
            }
        }
        if (!g_checking) { // (not the same ones each time the game is started)
            g.random ^= static_cast<uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count());
        }
        g.random |= 1;
        g.random ^= g.random << 13;
        g.random ^= g.random >> 17;
        g.random ^= g.random << 5;
        return can.empty() ? 0 : can[g.random % can.size()];
    }
    const Stage &Of(int wanted) {
        return g_stages[static_cast<size_t>(wanted - 1)];
    }

    // The game's camera. Where its stages have no ends its way is given some, a stage's width of them, and they go along with
    // it as it comes to one: the other stage stands at its own end there, and moves again as soon as the game's goes back
    void LookFrom(const Board &b, bool first) {
        g_host.stages->camera(b, g.camera);
        g.cameraOf = b.frame;
        if (g_host.stages->endless) {
            constexpr int kHalf = 200;
            g.slid = first ? g.camera.x : std::clamp(g.slid, g.camera.x - kHalf, g.camera.x + kHalf);
            g.camera.left = g.slid - kHalf;
            g.camera.right = g.slid + kHalf;
        }
    }

    // Where the guest's camera is to be for the game's: moved as far as the game's is (the ground goes by under the feet at
    // their own pace), the middles of the two stages at one another; a stage with less room than the game's goes at a pace
    // that brings both to their ends together
    // (`less`: at each end of both, the room the wide picture takes)
    int Across(const Camera &here, const Camera &there, int less) {
        const int room = here.right - here.left - 2 * less, has = there.right - there.left - 2 * less;
        const int middle = here.x - (here.left + here.right) / 2;
        const int moved = has >= room || room <= 0 ? middle : middle * has / room;
        const int most = std::max(has / 2, 0);
        return (there.left + there.right) / 2 + std::clamp(moved, -most, most);
    }
    // The game's camera as its picture shows it: the wide picture stops short of the stage's ends (NeoVideo::viewLeft)
    // (`viewLeft`: this picture's, or before it is known the last one's)
    Camera Seen(const Board &b, Camera c, int viewLeft, int &less) {
        less = b.video.widePicture.empty() ? 0 : NeoVideo::kMargin;
        if (less) {
            c.x += viewLeft + NeoVideo::kMargin;
        }
        return c;
    }

    // As the game's picture begins to be shown: the guest's frame done, and its picture lined up with the game's camera
    void Ready(void *of) {
        Board &b = *static_cast<Board *>(of);
        Runner &r = g_runner;
        r.Wait();
        if (!g_host.fighting(b) || r.stage < 0) { // (a state put on the board that is not in a fight: Redraw)
            b.video.stage = {};
            return;
        }
        const Stages &there = *g_known[static_cast<size_t>(r.game)].facts.stages;
        if (b.frame != g.cameraOf) { // (One frame less: the picture of a frame ahead, RedrawAhead)
            LookFrom(b, false);
        }
        const NeoVideo &from = r.board->video;
        NeoVideo::Stage &s = b.video.stage;
        s.behind = from.widePicture.data();
        s.front = from.stage.frontPicture.data();
        g_hostStage.Judge(b, s);
        // (the pixel of the guest's wide picture that is to be at the left of the game's: where the camera should be against
        // where it is, as far as the picture has more to show at its sides)
        // (a wide picture has none to spare: a few pixels of the edge again, while the other camera catches up)
        int less = 0;
        g.viewLeft = b.video.viewLeft;
        const Camera here = Seen(b, g.camera, g.viewLeft, less);
        const int wanted = Across(here, r.before, less) - NeoVideo::kMargin, has = r.before.x + from.viewLeft;
        const int spare = less ? 8 : NeoVideo::kMargin;
        s.across = std::clamp(wanted - has, -spare, spare);
        // (up and down: its ground's line under the fighters' feet, or up to a few pixels lower: they stand further in)
        const int feet = g_host.stages->floor + g.camera.up, ground = there.floor + r.before.up;
        s.down = std::min(ground - feet - std::max(0, there.floor - g_host.stages->floor), 0);
        // (with the ground's line gone under the picture nothing stands on it that is seen: from there on the stage goes down a
        // third as far, and less is shown of what it has none of, over its top)
        if (const int gone = std::max(0, NeoVideo::kHeight + 8 - there.floor); -s.down > gone) {
            s.down = -gone - (-s.down - gone) / 3;
        }
        if (g_checking) {
            // (the camera itself: a picture may stop short of it, where a layer of the stage does)
            const int off = std::abs((r.allTheWay ? CameraFor(r.before, wanted) : wanted + NeoVideo::kMargin) - r.before.x);
            static const bool log = getenv("NEOGECOMP_STAGE_LOG") != nullptr;
            if (log) {
                fprintf(stderr, "stage: frame %llu camera %d of %d..%d up %d; other's %d of %d..%d up %d, wanted %d; across %d down %d\n", static_cast<unsigned long long>(b.frame),
                        g.camera.x, g.camera.left, g.camera.right, g.camera.up, r.before.x, r.before.left, r.before.right, r.before.up, wanted + NeoVideo::kMargin, s.across, s.down);
            }
            g_check.shown++;
            g_check.gone += s.gone;
            g_check.tinted += s.tinted;
            if (log && (s.gone || s.tinted)) {
                fprintf(stderr, "stage: frame %llu %s\n", static_cast<unsigned long long>(b.frame), s.gone ? "gone" : "tinted");
            }
            g_check.off += off > kStep;
            g_check.most = std::max(g_check.most, off);
            g_check.run = off > 2 * kStep ? g_check.run + 1 : 0;
            g_check.longest = std::max(g_check.longest, g_check.run);
            g_check.mostDown = std::max(g_check.mostDown, -s.down);
            const uint32_t *at = s.behind + 40 * NeoVideo::kWideWidth;
            g_check.blank += std::all_of(at, at + 100 * NeoVideo::kWideWidth, [at](uint32_t p) { return p == *at; });
        }
    }

    void Off(Board &b) {
        if (b.video.stage.is) {
            b.video.stage = {};
        }
        g.shown = false;
    }
} // namespace

void SetFor(const std::string &id, const std::string &path) {
    g_sets.push_back({id, path});
}
void SetsIn(const std::string &place) {
    // (the folder of the sets; or the game's own set, a file or a folder of its files, as the launcher gives it: the others'
    // are looked for beside it)
    std::error_code error;
    const std::filesystem::path path(place);
    g_folders.clear();
    if (std::filesystem::is_directory(path, error)) {
        g_folders.push_back(place);
    }
    g_folders.push_back(path.has_parent_path() ? path.parent_path().string() : ".");
}

bool Offered(const std::vector<int> &values, size_t feature, int choice) {
    if (g_registered && feature == g_gameAt && choice >= kFirst) {
        const size_t game = static_cast<size_t>(choice - kFirst);
        return game < g_known.size() && !g_bad[game];
    }
    if (g_registered && feature == g_at && choice > 0) {
        const size_t stage = static_cast<size_t>(choice - 1);
        return stage < g_stages.size() && g_stages[stage].game == Value(values, g_gameAt) - kFirst;
    }
    return true;
}

size_t ResetWith(size_t feature) {
    return g_registered && feature == g_gameAt ? g_at : SIZE_MAX;
}

void Look() {
    for (size_t n = 0; n < g_known.size(); n++) {
        g_bad[n] = PathOf(g_known[n]).empty();
    }
}

void Register(const fight::Facts &facts, Game &game) {
    g_host = facts;
    g_known.clear();
    g_stages.clear();
    std::vector<std::string> games = {"This game", "Any other, at random"}, gameIds = {"off", "random"};
    std::vector<std::string> names = {"Any, at random"}, ids = {"any"};
    for (const Entry &entry : Entries()) {
        entry.game(); // (its facts, put in g_known by fight::GuestFacts)
        if (g_known.empty() || !g_known.back().id.empty()) {
            continue;
        }
        Known &k = g_known.back();
        k.id = entry.id;
        for (const GameEntry &other : AllGames()) {
            if (k.id == other.id) {
                k.config = other.config;
                k.name = GameConfigValueIn(other.config, "name");
                k.set = GameConfigValueIn(other.config, "rom_set");
            }
        }
        if (!k.facts.stages || !k.facts.stages->aim || !k.facts.model || k.config.empty()) {
            g_known.pop_back();
            continue;
        }
        const std::vector<const char *> &stages = k.facts.model->stages;
        for (size_t n = 0; n < stages.size(); n++) {
            g_stages.push_back({static_cast<int>(g_known.size()) - 1, static_cast<int>(n)});
            names.push_back(stages[n]);
            ids.push_back(k.id + "-" + std::to_string(n));
        }
        games.push_back(k.name);
        gameIds.push_back(k.id);
    }
    g_bad.assign(g_known.size(), false);
    Look(); // (the port may have said where the sets are before this)
    if (g_stages.empty()) {
        return;
    }
    game.pages.push_back({kPage, "", "Another Neo Geo fighting game's stage to fight on, and its music.", true});
    g_gameAt = game.features.size();
    game.features.push_back({kGameFeature, kPage, "Stages from",
                             "Fight on a stage of another Neo Geo fighting game, as that game shows it. It needs that game's ROM set: "
                             "the one the launcher has for it, or one beside this game's. The first time, the other game is made ready "
                             "for a few seconds while you play; until it is, the match is on its own stage. Only what you see and hear "
                             "changes: the fight, its walls and online play are as they are, and online each player has a stage of "
                             "their own.",
                             0, std::move(games), std::move(gameIds)});
    g_at = game.features.size();
    game.features.push_back({kFeature, kPage, "Stage", "Which of that game's stages: one, or another in each match.", 0, std::move(names),
                             std::move(ids)});
    g_musicAt = game.features.size();
    game.features.push_back({kMusicFeature, kPage, "Stage music",
                             "On another game's stage: that stage's own music, or this game's as ever.", 0,
                             {"The stage's", "This game's"}});
    g_registered = true;
}

void BeforeFrame(Board &b, const std::vector<int> &values, bool fighting) {
    if (!g_registered) {
        return;
    }
    const int from = Value(values, g_gameAt), chosen = Value(values, g_at);
    const bool one = from >= kFirst && chosen > 0 && chosen <= static_cast<int>(g_stages.size()) && Of(chosen).game == from - kFirst;
    const bool on = fighting && (!g_host.stages->shown || g_host.stages->shown(b));
    Runner &r = g_runner;
    // Which stage: one at random is picked for the next match as one is over, so that it is there in time
    if (from == kOwn || one) {
        g.picked = 0;
    } else if (!g.picked || from != g.from || (!on && !g.outside) || g_bad[static_cast<size_t>(Of(g.picked).game)]) {
        g.picked = Pick(from);
    }
    g.outside = !on;
    g.from = from;
    g.wanted = one ? chosen : g.picked;
    if (g.wanted && g_bad[static_cast<size_t>(Of(g.wanted).game)]) {
        g.wanted = 0;
    }
    if (!g.wanted) {
        if (g.making) {
            r.stop = true;
        }
        b.soundtrack.Loud();
        Off(b);
        if (!g.making || r.Busy()) {
            return;
        }
        g.making = false;
        return;
    }
    const Stage &want = Of(g.wanted);
    // (checks: the stage waited for, so that a run is the same each time)
    if (g.making && (g_checking || !r.Busy())) {
        r.Wait();
        g.making = false;
        if (!r.made && !r.stop) {
            fprintf(stderr, "stage: %s did not get to its round\n", g_known[static_cast<size_t>(r.making.game)].name.c_str());
            g_bad[static_cast<size_t>(r.making.game)] = true;
            return;
        }
    }
    if (g.making) {
        r.stop = r.making.game != want.game || r.making.number != want.number;
        b.soundtrack.Loud();
        Off(b);
        return;
    }
    r.Wait();
    if (!r.made || r.game != want.game || r.stage != want.number) {
        Off(b);
        b.soundtrack.Loud();
        r.stop = false;
        r.making = want;
        g.making = true;
        r.Ask(Runner::Job::Make);
        if (g_checking) {
            BeforeFrame(b, values, fighting);
        }
        return;
    }
    b.soundtrack.stageTunes = g_host.stages->tunes;
    // (only as someone plays: a game's demonstrations and title have tunes of its fights too. The BIOS's word for each
    // player, 1 playing and 2 asked to go on)
    const auto plays = [&b](size_t at) { return b.ram[at] == 1 || b.ram[at] == 2; };
    if (Value(values, g_musicAt) == 0 && (on || plays(0xFDB6) || plays(0xFDB7))) {
        b.soundtrack.quiet = true;
        // (a fight's tune heard where there is none, as Waku Waku 7's how to play has one: the game's, after a while)
        if (!on && b.soundtrack.state.frames > kNoFight) {
            b.soundtrack.Loud();
        }
    } else {
        b.soundtrack.Loud();
    }
    if (!on) {
        r.fresh = r.fresh || g.shown; // (the next match from its round's start)
        Off(b);
        return;
    }
    LookFrom(b, !g.shown);
    // A frame of the guest's for each new one of the game's (run-ahead's, run again and again, count once; so does a frame
    // online play runs again; after going back, by a state loaded or rewind, on from there)
    // (nor is one the input lag's measure looks at)
    const bool again = g.shown && (Looking() || (b.frame <= g.frame && b.frame + 16 > g.frame));
    g.again = again && !Looking() ? g.again + 1 : 0;
    if (!again || g.again > 32) {
        if (!g.shown || b.frame != g.frame + 1) { // (another fight, or a state loaded)
            g_hostStage = {};
        }
        g_hostStage.Learn(b);
        const Stages &there = *g_known[static_cast<size_t>(r.game)].facts.stages;
        g.frame = b.frame;
        g.again = 0;
        Camera now;
        there.camera(*r.board, now);
        int less = 0;
        const Camera here = Seen(b, g.camera, g.viewLeft, less);
        r.aimX = Across(here, now, less);
        r.allTheWay = less && there.allTheWay;
        if (r.allTheWay) {
            r.aimX = CameraFor(now, r.aimX - NeoVideo::kMargin);
        }
        r.aimUp = g.camera.up + std::max(0, g_host.stages->floor - there.floor);
        r.Ask(Runner::Job::Frame);
    }
    NeoVideo::Stage &s = b.video.stage;
    s.is = !g_host.stages->onlyThere ? g_host.stages->scenery : [](int sprite, uint8_t palette) {
        return g_host.stages->scenery(sprite, palette) || g_host.stages->onlyThere(sprite, palette);
    };
    s.panel = g_host.stages->panel;
    s.only = false;
    s.ready = Ready;
    s.of = &b;
    if (!s.behind) {
        r.Wait();
        s.behind = r.board->video.widePicture.data();
    }
    g.shown = true;
}

void MixSound(const Board &b, std::vector<int16_t> &into) {
    if (!g_registered || !g.shown) {
        return;
    }
    Runner &r = g_runner;
    r.Wait();
    // (heard while the game's own tune for the fight would be, and as loud)
    // (the two boards' frames are now and then a sample apart: what is over is kept for the next, and what is short is the
    // last again)
    const Soundtrack::State &music = b.soundtrack.state;
    const size_t channels = NeoSound::kChannels, count = std::min(into.size(), r.sound.size());
    if (b.soundtrack.Quiet(music.song) && count >= channels) {
        const int64_t level = static_cast<int64_t>(music.level) * music.allLevel / Soundtrack::kFull;
        for (size_t n = 0; n < into.size(); n++) {
            const int64_t one = r.sound[n < count ? n : count - channels + n % channels];
            into[n] = static_cast<int16_t>(std::clamp<int64_t>(into[n] + one * level / Soundtrack::kFull, -32768, 32767));
        }
    }
    const size_t over = r.sound.size() - count;
    r.sound.erase(r.sound.begin(), r.sound.end() - static_cast<std::ptrdiff_t>(over > into.size() / 2 ? 0 : over));
}

void Check(bool on) {
    g_checking = on;
}
bool Report(FILE *out) {
    fprintf(out, "stage check: %llu frames of another game's stage shown, its camera off in %llu (by %d at most; more than %d for %d frames together), "
                 "blank in %llu, moved down by %d at most; flashes: taken off in %llu, in other colours in %llu\n",
            static_cast<unsigned long long>(g_check.shown), static_cast<unsigned long long>(g_check.off), g_check.most, 2 * kStep, g_check.longest,
            static_cast<unsigned long long>(g_check.blank), g_check.mostDown, static_cast<unsigned long long>(g_check.gone),
            static_cast<unsigned long long>(g_check.tinted));
    return g_check.shown > 0 && g_check.longest < 60 && g_check.blank < 30;
}

} // namespace guest

namespace fight {
    Game GuestFacts(const Facts &facts) {
        guest::g_known.push_back({"", "", "", "", facts});
        return Game{};
    }
}

} // namespace neogecomp
