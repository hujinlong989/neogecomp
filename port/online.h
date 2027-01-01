// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp; after cps2recomp's.
// What the game's window has of online play (port/netplay.h; docs/ONLINE.md): the command line's --host, --join
// and --net-* options, the wait for the other player, and over the match the two players' names and win streaks, the
// set's score, the ping, the chat, the set's winner, and the match's own menu (Esc: training for both, reset, rematch,
// leaving). port/main.cpp runs
// the match's frames through Netplay.
#pragma once

#include "hud.h"
#include "netplay.h"

#include "../recomp-common/menu_sdl.h"
#include "../recomp-common/overlay_text.h"

#include <SDL3/SDL.h>

#include <cstdint>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace port {

// The game as online play asks for it (NetGame), from port/main.cpp's own parts
struct FnGame : NetGame {
    std::string id, title;
    uint32_t build = 0;
    double frameSeconds = 1 / 60.0;
    int mostAhead = Netplay::kMostAhead;
    std::function<void(std::vector<uint8_t> &)> keep;
    std::function<bool(const std::vector<uint8_t> &)> putBack;
    std::function<void()> coming;
    std::function<int()> hostIn;
    std::function<void(int)> reset;
    std::function<void(int)> keepAt, back, drop;
    std::function<void()> keepEarly, backEarly;
    std::function<void(const uint16_t *, bool)> step;
    std::function<uint32_t()> hash;
    std::function<FirstTo::Frame()> setFrame; // (none: no sets)
    std::function<void(uint64_t)> recordBegin;                              // (none: no match replays)
    std::function<void(uint64_t, const uint16_t *, uint32_t)> recordFrame;
    std::function<void(int, const std::string &, uint64_t)> event; // (none: events do nothing)
    std::function<void(uint64_t)> eventsBefore;
    std::vector<int> *features = nullptr;

    std::string GameId() const override { return id; }
    std::string Title() const override { return title; }
    uint32_t Build() const override { return build; }
    void KeepState(std::vector<uint8_t> &out) override { keep(out); }
    bool PutBackState(const std::vector<uint8_t> &in) override { return putBack(in); }
    void MatchComing() override { coming(); }
    int HostIn() const override { return hostIn ? hostIn() : 0; }
    void Reset(int kind) override { reset(kind); }
    int Feature(size_t index) const override { return index < features->size() ? (*features)[index] : 0; }
    void SetFeatureForNow(size_t index, int value) override {
        if (index < features->size()) {
            (*features)[index] = value;
        }
    }
    void Keep(int which) override { keepAt(which); }
    void BackTo(int which) override { back(which); }
    void Drop(int which) override { drop(which); }
    void KeepEarly() override { if (keepEarly) keepEarly(); }
    void BackEarly() override { if (backEarly) backEarly(); }
    void Step(const uint16_t players[2], bool shown) override { step(players, shown); }
    uint32_t StateHash() override { return hash(); }
    double FrameSeconds() const override { return frameSeconds; }
    int MostAhead() const override { return mostAhead; }
    bool CountsSets() const override { return static_cast<bool>(setFrame); }
    FirstTo::Frame SetFrame() override { return setFrame ? setFrame() : FirstTo::Frame{}; }
    void RecordBegin(uint64_t at) override {
        if (recordBegin) {
            recordBegin(at);
        }
    }
    void RecordFrame(uint64_t at, const uint16_t players[2], uint32_t hash) override {
        if (recordFrame) {
            recordFrame(at, players, hash);
        }
    }
    void Event(int player, const std::string &text, uint64_t at) override {
        if (event) {
            event(player, text, at);
        }
    }
    void EventsBefore(uint64_t at) override {
        if (eventsBefore) {
            eventsBefore(at);
        }
    }
};

struct OnlineOptions {
    bool wanted = false; // (--host or --join)
    Netplay::Settings net;
    std::string hashes;  // (--net-hashes FILE: each confirmed frame's hash, every second's: the sync tests)
    std::string say;     // (--net-say [FRAME:]TEXT: said in the chat at that frame of the match, for tests)
    uint64_t sayAt = 120;
    std::string log;     // (--net-log FILE: every confirmed frame's controls and hash, for finding where two games part)
    bool rematch = false; // (--net-rematch: a rematch asked as soon as a set is won, for tests)
    // (--net-training FRAME[,FRAME...]: the host starts a training session for both at each frame of the match, or ends
    // the one under way, as the match's menu's Training row does, for tests)
    std::vector<uint64_t> training;

    // An option of online play's at argv[i] (and its value, after it): taken, and true
    bool Take(int argc, char **argv, int &i) {
        const std::string a = argv[i];
        auto next = [&]() { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--host") {
            wanted = net.hosting = true;
            if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                net.port = atoi(next());
            }
        } else if (a == "--join") {
            wanted = true;
            net.address = next();
        } else if (a == "--watch") {
            wanted = net.watching = true; // (a viewer of a running match, by its code: controls no one)
            net.address = next();
        } else if (a == "--net-spectators") {
            net.spectators = true; // (hosting: viewers may watch the match)
        } else if (a == "--net-arcade") {
            net.arcade = true; // (hosting: the game played alone until the other player comes into it)
        } else if (a == "--net-list") {
            net.listed = true;
        } else if (a == "--net-name") {
            net.name = next();
        } else if (a == "--net-invite") {
            // (two waiting room ids: 12 hex digits each)
            const std::string v = next();
            const size_t colon = v.find(':');
            const auto id = [](const std::string &t) { return t.size() == 12 && t.find_first_not_of("0123456789abcdef") == std::string::npos; };
            if (colon != std::string::npos && id(v.substr(0, colon)) && id(v.substr(colon + 1))) {
                net.invite = v.substr(0, colon);
                net.from = v.substr(colon + 1);
            }
        } else if (a == "--net-invite-name") {
            net.inviteName = next();
        } else if (a == "--net-service") {
            net.service = next();
        } else if (a == "--net-port") {
            net.port = atoi(next()); // (the UDP port hosting uses, --host's or the menu's Host a match)
        } else if (a == "--net-delay") {
            net.delay = atoi(next());
        } else if (a == "--net-relay") {
            // (on: the relay beside the direct ways, the last resort; only: every packet through it, to try it; off: none)
            const std::string how = next();
            net.relay = how == "only" ? 1 : how == "off" ? -1 : 0;
        } else if (a == "--net-forward") {
            net.forward = std::string(next()) != "off"; // (the router asked to forward a port: on unless off)
        } else if (a == "--net-fake") {
            // LAG[:JITTER[:LOSS]]: each packet sent LAG ms late, give or take JITTER, and LOSS in a hundred lost (tests)
            const std::string v = next();
            const size_t colon = v.find(':'), second = colon == std::string::npos ? colon : v.find(':', colon + 1);
            net.fakeLag = atoi(v.c_str());
            net.fakeJitter = colon == std::string::npos ? 0 : atoi(v.c_str() + colon + 1);
            net.fakeLoss = second == std::string::npos ? 0 : atoi(v.c_str() + second + 1);
        } else if (a == "--net-hashes") {
            hashes = next();
        } else if (a == "--net-rematch") {
            rematch = true;
        } else if (a == "--net-training") {
            for (const char *p = next(); *p;) {
                char *end = nullptr;
                training.push_back(strtoull(p, &end, 10));
                p = *end == ',' ? end + 1 : end;
                if (end == p && *p) {
                    break;
                }
            }
        } else if (a == "--net-log") {
            log = next();
        } else if (a == "--net-say") {
            say = next();
            const size_t colon = say.find(':');
            if (colon != std::string::npos && colon > 0 && say.find_first_not_of("0123456789") == colon) {
                sayAt = strtoull(say.c_str(), nullptr, 10);
                say.erase(0, colon + 1);
            }
        } else {
            return false;
        }
        return true;
    }
};

// What a Neo Geo picture's font dot is in a picture `w` x `h` (the hud's, three times the board's, or the board's own
// on an arcade monitor): a pixel of a 224-line picture, as cps2recomp's readout has it
inline int BoardDot(int w, int h) {
    return std::max((std::min(w, h) + 112) / 224, 1);
}

// cps2recomp's small letters for a name: U+00C0 to U+00FF as the capital each is drawn as
inline std::string SmallHudName(const std::string &name) {
    static constexpr char kPlain[] = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYPSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYPY";
    std::string plain;
    for (size_t at = 0, bytes = 0; at < name.size(); at += bytes) {
        const uint32_t c = recomp::text::Decode(name.data() + at, name.size() - at, bytes);
        if (c >= 0xC0 && c <= 0xFF) {
            plain += kPlain[c - 0xC0];
        } else {
            plain.append(name, at, bytes ? bytes : 1);
        }
        if (!bytes) {
            bytes = 1;
        }
    }
    return plain;
}

// The online match's look over the game, cps2recomp's (its Port::Overlays): drawn in the board's pixels, a font dot a
// board pixel, boxes see-through as the Overlay opacity says. `s` board pixels to the picture's
struct BoardCanvas {
    recomp::text::Canvas canvas;
    int s, W, H;
    bool plates; // (boxes behind the words: port/hud.h's Plates)
    BoardCanvas(uint32_t *px, int w, int h, const OverlayOpacity &opacity) : canvas{px, w, h}, s(BoardDot(w, h)), W(w / s), H(h / s), plates(Plates(opacity)) {}
    void Fill(float x, float y, float w, float h, recomp::text::Color c) const {
        canvas.Fill(x * s, y * s, w * s, h * s, c);
    }
    // A line of the port's own (recomp-common's overlay_text.h) with its box: x of its letters, y of the box's top
    void Line(float x, float y, recomp::overlay::Size size, recomp::text::Color box, recomp::text::Color ink, const std::string &text) const {
        if (plates) {
            Fill(x - 3, y, static_cast<float>(recomp::overlay::Width(text, size) + 6), static_cast<float>(recomp::overlay::LineHeight(size)), box);
        }
        Words(x, y, size, ink, text);
    }
    void Words(float x, float y, recomp::overlay::Size size, recomp::text::Color ink, const std::string &text) const {
        recomp::overlay::Draw(canvas, std::floor(x) * s, y * s, size, ink, text, s);
    }
};

class OnlineScreen {
public:
    static constexpr uint64_t kChatTicks = 6 * 60; // (how long a line of the chat stays)
    static constexpr const char *kMatchPage = "Online match";
    static constexpr const char *kStatsPage = "Network stats";
    static constexpr const char *kTrainingPage = "Training";

    // The match's own menu (cps2recomp's Menu::OpenOnline): Esc, F1, a gamepad's menu button or Start and Select together
    // open it over the game, which goes on for both; the arrows, the d-pad or the stick choose, A or Enter does, B or
    // Backspace goes back. Its Match tab has what both players' game does (training for both, reset, rematch), its
    // Network stats tab this player's own readouts; along its top Mute and leaving the match.
    recomp::Menu menu;
    bool menuWanted = false; // (Event asked for it: port/main.cpp opens it with OpenMenu, its rows as they are now)
    bool resetAsked = false; // (its Reset game: taken by port/main.cpp, which asks Netplay::AskReset)
    // (the host's in a fighting game (trainingOffered: port/main.cpp's): a training session started for both, or ended,
    // Netplay::kResetTraining and kResetVersus)
    bool trainingOffered = false, trainingAsked = false, versusAsked = false;
    bool leaveAsked = false; // (its Leave the match, or Stop watching)
    bool setupAsked = false; // (its Set up buttons: port/main.cpp opens the panel over the menu, which stays open)
    // (that panel drawn in place of the menu while it is open: port/main.cpp's)
    std::function<bool(uint32_t *pixels, int w, int h)> setupPanel = [](uint32_t *, int, int) { return false; };

    bool MenuOpen() const {
        return menu.IsOpen();
    }
    // The menu's rows of the game's features (port/main.cpp's: each value read and set there): on the Network stats tab this
    // player's own; on the Training tab the training session's options, the host's for both (set: sent as an event, so both
    // games have it at the same frame) and shown to the other player as the host has them (`set` none: the value alone)
    struct OwnRow {
        recomp::MenuFeature row;
        std::function<int()> get;
        std::function<void(int)> set;
    };
    void OpenMenu(Netplay &net, bool hostedFromMenu, bool compact, std::vector<OwnRow> own, std::function<bool()> muted,
                  std::function<void(bool)> setMuted, const recomp::MenuConfig &look) {
        enum { kLeave = 1 };
        recomp::MenuConfig config;
        const bool watching = net.Watching();
        const char *leave = watching ? "Stop watching" : hostedFromMenu ? "Leave the match (play alone)" : "Leave the match";
        const char *leaveSays = watching          ? "Stops watching the match and goes back."
                                : hostedFromMenu ? "Ends the match for both: your own game comes back, still hosted."
                                                  : "Ends the match for both players.";
        config.bar = {{recomp::MenuRow::Mute}, {recomp::MenuRow::Action, kLeave, leave, leaveSays}};
        config.groups = {{{recomp::MenuRow::Page, 0, kMatchPage}}, {{recomp::MenuRow::Resume}}}; // (not shown when tabbed)
        config.pages.push_back({kMatchPage, "", watching ? "The match you are watching." : "The match's modes, for both players.", false});
        config.tabs.push_back({"Match", {kMatchPage}});
        m_commands.clear();
        auto command = [&](Command kind, const char *title, const char *says, const char *page = kMatchPage) {
            m_commands.push_back(kind);
            config.commands.push_back({page, title, says});
        };
        const bool host = !watching && net.Hosting();
        if (watching) {
            command(Command::Leave, "Stop watching", "Stops watching the match and goes back.");
        } else {
            if (host && net.Training()) {
                command(Command::Versus, "Back to Versus",
                        "Ends the training session for both players: the game starts again from the board's reset, and each "
                        "presses Start to come back in.");
            }
            if (net.Set().Winner() >= 0) {
                command(Command::Rematch, rematch ? "Rematch: asked" : "Rematch",
                        rematch ? "Waiting for the other player to ask for the rematch too."
                                : "The same set again from 0-0, once the other player asks for it too.");
            }
            command(Command::Reset, "Reset game",
                    "The game starts again from the board's reset, for both players at once, as F3 does in Fightcade: for a game "
                    "that got stuck. The other player is told who reset it.");
            command(Command::ButtonSetup, "Set up buttons",
                    "A picture of the control panel: press the button on your own stick or pad you want for each one as it "
                    "lights up. Then try them; Start keeps them, as the launcher's Controllers page does. Yours alone: the "
                    "game stands still for both players meanwhile.");
            if (trainingOffered) {
                // (the training session's tab, as cps2recomp's Training page online: the host's Start and its options for
                // both; the other player sees them as the host has them)
                config.pages.push_back({kTrainingPage, "",
                                        host ? "A training session for both players: its Start, and its options for both."
                                             : "The training session's options, as the host sets them.",
                                        true});
                config.tabs.push_back({kTrainingPage, {kTrainingPage}});
                if (host) {
                    command(Command::Training, net.Training() ? "Start again" : "Start",
                            "Starts a training session for both players at once: each chooses their own character, then no "
                            "clock and no knock-outs (as the options below say), with the options below for both: you set "
                            "them, the other player sees them. The set's score waits meanwhile.",
                            kTrainingPage);
                    if (net.Training()) {
                        command(Command::Versus, "Back to Versus",
                                "Ends the training session for both players: the game starts again from the board's reset.",
                                kTrainingPage);
                    }
                }
            }
            bool stats = false;
            for (const OwnRow &r : own) {
                stats = stats || r.row.category == kStatsPage;
            }
            if (stats) {
                config.pages.push_back({kStatsPage, "", "The ping, the input delay and the connection's readings on your screen.", true});
                config.tabs.push_back({kStatsPage, {kStatsPage}});
            }
        }
        m_own.clear();
        for (OwnRow &r : own) {
            if (watching || (r.row.category == kTrainingPage && !trainingOffered)) {
                continue;
            }
            if (!r.set) {
                // (the host's choice, shown: its value alone)
                const int v = r.get();
                r.row.choices = {r.row.choices.empty() ? (v ? "On" : "Off")
                                                       : r.row.choices[static_cast<size_t>(std::clamp(v, 0, static_cast<int>(r.row.choices.size()) - 1))]};
                r.get = [] { return 0; };
            }
            config.features.push_back(r.row);
            m_own.push_back(std::move(r));
        }
        config.value = [this](size_t row) { return row < m_own.size() ? m_own[row].get() : 0; };
        config.setValue = [this](size_t row, int value) {
            if (row < m_own.size() && m_own[row].set) {
                m_own[row].set(value); // (none: the host's, shown only)
            }
        };
        config.muted = std::move(muted);
        config.setMuted = std::move(setMuted);
        config.confirmName = look.confirmName;
        config.closeName = look.closeName;
        config.tabsName = look.tabsName;
        config.backName = look.backName;
        menu = recomp::Menu();
        menu.SetCompact(compact);
        menu.Configure(std::move(config));
        menu.Open();
    }
    // What the menu's row chosen does: the flags above set for port/main.cpp, the menu closed
    void Chose(const recomp::Menu::Chosen &chosen, Netplay &net) {
        Command kind = Command::None;
        if (chosen.kind == recomp::Menu::Chosen::Command && chosen.id >= 0 && static_cast<size_t>(chosen.id) < m_commands.size()) {
            kind = m_commands[static_cast<size_t>(chosen.id)];
        } else if (chosen.kind == recomp::Menu::Chosen::Action) {
            kind = Command::Leave;
        }
        switch (kind) {
        case Command::Leave: leaveAsked = true; break;
        case Command::Reset: resetAsked = true; break;
        case Command::Training: trainingAsked = true; break;
        case Command::Versus: versusAsked = true; break;
        case Command::ButtonSetup: setupAsked = true; return; // (over the menu: back to it after)
        case Command::Rematch:
            if (net.Set().Winner() >= 0) {
                rematch = true; // (sent with this side's controls until the set starts again: port/main.cpp)
            }
            break;
        case Command::None: return;
        }
        menu.Close();
    }

    // A key or button in a match: true if online play took it (the chat being typed, the menu open or opened)
    bool Event(const SDL_Event &e, SDL_Window *window, Netplay &net, uint64_t tick) {
        if (e.type == SDL_EVENT_TEXT_INPUT && typing) {
            line += e.text.text;
            if (line.size() > Netplay::kChatMost) {
                line.resize(Netplay::kChatMost);
            }
            return true;
        }
        const bool key = e.type == SDL_EVENT_KEY_DOWN, button = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        if (!key && !button) {
            return typing && (e.type == SDL_EVENT_KEY_UP);
        }
        const int code = key ? e.key.scancode : -1;
        const int pad = button ? e.gbutton.button : -1;
        if (typing) {
            if (code == SDL_SCANCODE_RETURN || code == SDL_SCANCODE_KP_ENTER) {
                Said(net, line, tick);
                line.clear();
                Stop(window);
            } else if (code == SDL_SCANCODE_ESCAPE || pad == SDL_GAMEPAD_BUTTON_RIGHT_STICK) {
                line.clear();
                Stop(window);
            } else if (code == SDL_SCANCODE_BACKSPACE && !line.empty()) {
                line.pop_back();
            }
            return key; // (the keyboard is the chat's while typing; a gamepad still plays)
        }
        // (Esc, F1, a gamepad's menu buttons as the player chose them on the launcher's Controllers page: the menu opened,
        // or closed from any page; in it the rest are its own, which port/main.cpp reads as they are held)
        const bool menuKey = (key && !e.key.repeat && (code == SDL_SCANCODE_ESCAPE || code == SDL_SCANCODE_F1)) ||
                             (button && recomp::sdl::MenuButton(static_cast<SDL_GamepadButton>(pad)));
        if (menu.IsOpen()) {
            if (menuKey) {
                menu.Close();
            }
            return true;
        }
        if (menuKey) {
            AskMenu(net, tick);
            return true;
        }
        if (!net.Watching() && ((key && !e.key.repeat && code == SDL_SCANCODE_T) || pad == SDL_GAMEPAD_BUTTON_RIGHT_STICK)) {
            typing = true;
            line.clear();
            SDL_StartTextInput(window);
            return true;
        }
        return false;
    }
    bool Typing() const {
        return typing;
    }
    // The menu's key or button pressed in a match: the first press only says to press again (pressed by mistake, the menu
    // would take the controls and stand the game still for both); one within two seconds opens it, as cps2recomp's
    // MenuAsked. A viewer's opens at once (it stands nothing still)
    void AskMenu(Netplay &net, uint64_t tick) {
        if (net.Watching() || tick < askUntil) {
            askUntil = 0;
            menuWanted = true;
        } else {
            askUntil = tick + 120;
        }
    }
    // (the set won: this player has asked for a rematch, which their controls say until both have: Netplay::kRematchBit)
    bool rematch = false;
    // A match begun (a new Netplay): no rematch asked, none seen, no menu
    void NewMatch(uint64_t tick = 0) {
        rematch = false;
        rematchesSeen = 0;
        menu.Close();
        hintUntil = tick + 600;
    }
    // What has come in the chat, taken into the lines shown
    void Hear(Netplay &net, uint64_t tick) {
        const std::string name = net.Name(1 - net.Local());
        for (const std::string &heard : net.TakeHeard()) {
            chat.push_back({(name.empty() ? "Player " + std::to_string(2 - net.Local()) : name) + ": " + heard, tick + kChatTicks, false});
        }
        while (chat.size() > 4) {
            chat.erase(chat.begin());
        }
    }
    // A line of the match itself in the chat's place ("Ann reset the game")
    void Told(const std::string &text, uint64_t tick) {
        chat.push_back({text, tick + kChatTicks, false});
        while (chat.size() > 4) {
            chat.erase(chat.begin());
        }
    }
    // A line said (the chat, or --net-say)
    void Said(Netplay &net, const std::string &text, uint64_t tick) {
        if (text.empty()) {
            return;
        }
        net.Say(text);
        const std::string name = net.Name(net.Local());
        chat.push_back({(name.empty() ? "You" : name) + ": " + text.substr(0, Netplay::kChatMost), tick + kChatTicks, true});
    }

    // Over the match, as cps2recomp has it (its small letters on see-through boxes): along the top in the middle the set's
    // score with each player's name beside it ("ANN  2  FT3  1  BOB"; TRAINING in a session, the names alone in Casual
    // without a count), a win streak of two or more at the player's side; at the bottom in the middle the network readout
    // (or the ping and the delay), PRESS START TO JOIN, the set's winner, SPECTATING for a viewer; the chat
    // at the left above that; and the match's menu over it all while open
    void Match(Hud &hud, Netplay &net, bool localIn, bool showPing, bool showDelay, int showStats, bool hideNames, bool hideStreak, bool hideSpectators,
               uint64_t tick, const OverlayOpacity &opacity, recomp::overlay::Size textSize, bool fighting) {
        if (net.Rematches() != rematchesSeen) {
            // (both asked: the set from 0-0 again, on both sides at the same frame)
            rematchesSeen = net.Rematches();
            rematch = false;
            Told("REMATCH: " + net.Set().Format() + " FROM 0-0", tick);
        }
        // (what is drawn, as words: drawn again when it changes)
        std::string key;
        const bool watching = net.Watching();
        std::string names[2];
        for (int side = 0; side < 2; side++) {
            names[side] = SmallHudName(net.Name(side));
            if (names[side].empty()) {
                names[side] = side == net.Local() && !watching ? "YOU" : "PLAYER " + std::to_string(side + 1);
            }
        }
        const int streak[2] = {hideStreak ? 0 : net.Streak(0), hideStreak ? 0 : net.Streak(1)};
        std::string middle; // (the strip's middle: the set's format, or TRAINING)
        bool scores = false;
        if (net.Training()) {
            middle = "TRAINING";
        } else if (net.Set().Counting()) {
            middle = net.Set().Target() ? "FT" + std::to_string(net.Set().Target()) : "-";
            scores = true;
        }
        std::vector<std::pair<std::string, recomp::text::Color>> bottom; // (from the lowest up)
        if (watching) {
            bottom.push_back({"SPECTATING", {200, 200, 210, 255}});
        } else {
            const std::string delays = net.TheirDelay() == net.Delay() ? std::to_string(net.Delay())
                                                                        : std::to_string(net.Delay()) + " (" + std::to_string(net.TheirDelay()) + ")";
            const std::string relay = net.Relayed() ? "   RELAY" : "";
            std::string text;
            if (net.Silent() > 1000) {
                text = "WAITING FOR THE OTHER PLAYER";
            } else if (showPing && showDelay) {
                text = "PING " + std::to_string(net.Ping()) + " ms   DELAY " + delays + relay;
            } else if (showPing) {
                text = "PING " + std::to_string(net.Ping()) + " ms" + relay;
            } else if (showDelay) {
                text = "DELAY " + delays + relay;
            } else if (net.Relayed()) {
                text = "RELAY";
            }
            if (showStats && net.Silent() <= 1000) {
                text.clear(); // (the network readout, below, says these)
            }
            if (!text.empty()) {
                bottom.push_back({text, {255, 255, 255, 255}});
            }
            if (tick < askUntil) {
                bottom.push_back({"PRESS AGAIN FOR THE MENU", {255, 255, 255, 255}});
            }
            if (!localIn) {
                bottom.push_back({"PRESS START TO JOIN", (tick / 30) % 2 ? recomp::text::Color{255, 255, 255, 255} : recomp::text::Color{255, 210, 80, 255}});
            }
            // (the network readout: Detailed's second line, lowest, then the ping and its jitter, with Detailed's rollbacks:
            // the most frames one of the last second went back, and how many)
            if (showStats && net.Silent() <= 1000) {
                const int local = net.Local();
                if (showStats > 1) {
                    bottom.push_back({"P1 DELAY " + std::to_string(local == 0 ? net.Delay() : net.TheirDelay()) + "   P2 DELAY " +
                                          std::to_string(local == 1 ? net.Delay() : net.TheirDelay()),
                                      {255, 255, 255, 255}});
                }
                std::string first = "PING " + std::to_string(net.Ping()) + "  JIT " + std::to_string(net.Jitter());
                if (showStats > 1) {
                    int count = 0, most = 0;
                    net.Rollbacks(count, most);
                    first += "  ROLLBACK " + std::to_string(most) + "F x" + std::to_string(count);
                }
                bottom.push_back({first + relay, {255, 255, 255, 255}});
            }
            // (the spectators, for five seconds as one comes or goes: the host's own count, or as the host said it)
            if (net.SpectatorCount() != spectatorsLast) {
                spectatorsLast = net.SpectatorCount();
                spectatorsUntil = tick + 300;
            }
            if (tick < spectatorsUntil && !hideSpectators) {
                bottom.push_back({spectatorsLast > 0 ? std::to_string(spectatorsLast) + (spectatorsLast == 1 ? " SPECTATOR" : " SPECTATORS") : "NO SPECTATORS",
                                  {255, 210, 80, 255}});
            }
        }
        if (net.Set().Winner() >= 0) {
            bottom.push_back({"PLAYER " + std::to_string(net.Set().Winner() + 1) + " WINS THE " + net.Set().Format() + " SET", {255, 255, 255, 255}});
            if (!watching) {
                bottom.push_back({rematch ? "WAITING FOR THE OTHER PLAYER'S REMATCH" : "MENU: REMATCH", {255, 210, 80, 255}});
            }
        }
        // (the other player's menu open, the game standing still for both meanwhile: Netplay::kPauseBit)
        std::string pausedBy;
        if (!watching && net.TheirPause()) {
            const std::string name = net.Name(1 - net.Local());
            pausedBy = (name.empty() ? (net.Hosting() ? std::string("The other player") : std::string("The host")) : name) +
                       " is changing their settings";
        }
        std::vector<std::pair<std::string, recomp::text::Color>> chatLines; // (from the lowest up)
        if (typing) {
            chatLines.push_back({"Enter: send   Esc or right stick click: cancel", {170, 170, 170, 255}});
            chatLines.push_back({"Say: " + line + ((tick / 20) % 2 ? "_" : " "), {255, 210, 80, 255}});
        } else if (!watching && tick < hintUntil) {
            chatLines.push_back({"Chat: T, or a gamepad's right stick click", {170, 170, 170, 255}});
        }
        for (auto it = chat.rbegin(); it != chat.rend(); ++it) {
            if (typing || it->until > tick) {
                chatLines.push_back({it->text, it->mine ? recomp::text::Color{170, 200, 255, 255} : recomp::text::Color{255, 255, 255, 255}});
            }
        }
        key += std::to_string(opacity.panel) + "|" + (hideNames ? "" : names[0] + "|" + names[1]) + "|" + std::to_string(streak[0]) + "," +
               std::to_string(streak[1]) + "|" + middle + "|" + (scores ? std::to_string(net.Set().Score(0)) + "-" + std::to_string(net.Set().Score(1)) : "");
        for (const auto &l : bottom) {
            key += "|b" + l.first + std::to_string(l.second.b);
        }
        for (const auto &l : chatLines) {
            key += "|c" + l.first;
        }
        key += "|p" + pausedBy + "|" + std::to_string(static_cast<int>(textSize));
        const recomp::text::Color panel{20, 22, 30, opacity.panel};
        hud.Layer(key, [=, &net](uint32_t *px, int w, int h, float) {
            namespace overlay = recomp::overlay;
            const BoardCanvas c(px, w, h, opacity);
            const auto wide = [](const std::string &text, overlay::Size size) { return static_cast<float>(text.empty() ? 0 : overlay::Width(text, size)); };
            // (the strip along the top: in the size chosen, or the largest under it both names fit beside the score in)
            overlay::Size topSize = textSize;
            int room[2] = {c.W / 2, c.W - c.W / 2};
            // (the strip in the middle of the top: the score with the names beside it, kept in the middle whatever their
            // lengths)
            if (!middle.empty() || !hideNames) {
                const std::string left = scores ? std::to_string(net.Set().Score(0)) : "", right = scores ? std::to_string(net.Set().Score(1)) : "";
                const auto beside = [&](overlay::Size size) {
                    return (static_cast<float>(c.W) - wide(middle, size)) / 2.0f - 6 - wide(left, size) - 12;
                };
                while (!hideNames && topSize != overlay::Size::Small && std::max(wide(names[0], topSize), wide(names[1], topSize)) > beside(topSize)) {
                    topSize = static_cast<overlay::Size>(static_cast<int>(topSize) - 1);
                }
                const float leftWidth = wide(left, topSize), middleWidth = wide(middle, topSize), rightWidth = wide(right, topSize);
                const float centre = std::floor((c.W - middleWidth) / 2.0f);
                const float leftAt = centre - (middle.empty() ? 3 : 6) - leftWidth, rightAt = centre + middleWidth + (middle.empty() ? 3 : 6);
                float stripLeft = middle.empty() ? centre : leftAt, stripRight = middle.empty() ? centre : rightAt + rightWidth;
                std::string shownNames[2];
                float nameX[2] = {};
                if (!hideNames) {
                    for (int side = 0; side < 2; ++side) {
                        shownNames[side] = names[side];
                        const float space = side == 0 ? leftAt - 12 : c.W - rightAt - rightWidth - 12;
                        if (wide(shownNames[side], topSize) > space) {
                            shownNames[side].resize(recomp::text::Bytes(shownNames[side].data(), shownNames[side].size(),
                                                                        static_cast<size_t>(std::max(0.0f, space) / overlay::CharWidth(topSize))));
                        }
                        const float width = wide(shownNames[side], topSize);
                        nameX[side] = side == 0 ? leftAt - (left.empty() ? 3 : 9) - width : rightAt + rightWidth + (right.empty() ? 3 : 9);
                        stripLeft = std::min(stripLeft, nameX[side]);
                        stripRight = std::max(stripRight, nameX[side] + width);
                    }
                }
                const int x0 = std::max(0, static_cast<int>(std::floor(stripLeft)) - 3);
                const int x1 = std::min(c.W, static_cast<int>(std::ceil(stripRight)) + 3);
                room[0] = x0;
                room[1] = c.W - x1;
                if (c.plates) {
                    c.Fill(static_cast<float>(x0), 0, static_cast<float>(x1 - x0), static_cast<float>(overlay::LineHeight(topSize)), panel);
                }
                if (scores) {
                    c.Words(leftAt, 0, topSize, {0, 220, 220, 255}, left);
                    c.Words(rightAt, 0, topSize, {0, 220, 220, 255}, right);
                }
                if (!middle.empty()) {
                    c.Words(centre, 0, topSize, {255, 210, 80, 255}, middle);
                }
                for (int side = 0; side < 2; ++side) {
                    if (!shownNames[side].empty()) {
                        c.Words(nameX[side], 0, topSize, {255, 255, 255, 255}, shownNames[side]);
                    }
                }
            }
            // (a win streak of two or more, at its side of the top)
            for (int side = 0; side < 2; side++) {
                if (streak[side] < 2) {
                    continue;
                }
                std::string text = "STREAK " + std::to_string(streak[side]);
                if (wide(text, topSize) > static_cast<float>(room[side]) - 14) {
                    text = "W" + std::to_string(streak[side]);
                }
                c.Line(side == 0 ? 10.0f : c.W - 10.0f - wide(text, topSize), 0, topSize, panel, {255, 210, 80, 255}, text);
            }
            // (the lines at the bottom in the middle, going up)
            // (Detailed's two lines above a fighting game's power gauges)
            constexpr int kGauges = 22;
            float up = static_cast<float>(c.H - 1 - (fighting && !watching && showStats > 1 ? kGauges : 0));
            for (const auto &[text, colour] : bottom) {
                const overlay::Size size = overlay::Fitting(text, textSize, c.W - 10);
                const std::vector<std::string> parts = overlay::Lines(text, size, c.W - 10);
                for (auto it = parts.rbegin(); it != parts.rend(); ++it) {
                    up -= static_cast<float>(overlay::LineHeight(size));
                    c.Line(std::floor((static_cast<float>(c.W) - wide(*it, size)) / 2), up, size, panel, colour, *it);
                }
                up -= 1;
            }
            // (the chat at the left, above those, the newest lowest; a line too long goes on to the next at a word)
            const float chatTall = static_cast<float>(overlay::LineHeight(textSize));
            float chatY = std::min(static_cast<float>(c.H) - 37.0f, up - 2) - chatTall;
            const int chatRoom = c.W - 26;
            for (const auto &[text, colour] : chatLines) {
                const std::vector<std::string> parts =
                    overlay::Lines(text, textSize, overlay::Width(text, textSize) <= chatRoom ? chatRoom : chatRoom - 2 * overlay::CharWidth(textSize));
                for (size_t n = parts.size(); n-- > 0;) {
                    c.Line(10, chatY, textSize, panel, colour, (n ? "  " : "") + parts[n]);
                    chatY -= chatTall;
                }
            }
            if (!pausedBy.empty()) {
                const float dot = static_cast<float>(c.s), width = overlay::WordsWidth(pausedBy.c_str(), dot, dot) / dot;
                const float x = (c.W - width) / 2, top = c.H / 2.0f - 40;
                c.Fill(x - 6, top - 4, width + 12, 16, {20, 22, 30, 235});
                overlay::Words(c.canvas, x * dot, top * dot, dot, {255, 210, 80, 255}, pausedBy.c_str(), dot);
            }
        }, false);
        if (menu.IsOpen()) {
            // (the match's menu, over the game, which goes on: drawn again every frame, as it is)
            hud.Layer("menu " + std::to_string(tick), [this](uint32_t *px, int w, int h, float) {
                if (!setupPanel(px, w, h)) {
                    menu.Draw(px, w, h);
                }
            }, true);
        }
    }

private:
    enum class Command { None, Leave, Reset, Training, Versus, Rematch, ButtonSetup };
    std::vector<Command> m_commands; // (the menu's commands, in their order)
    std::vector<OwnRow> m_own;
    struct ChatLine {
        std::string text;
        uint64_t until;
        bool mine;
    };
    std::vector<ChatLine> chat;
    bool typing = false;
    uint64_t hintUntil = 600;
    int spectatorsLast = 0; // (how many watch, as last said, and till when it is said)
    uint64_t spectatorsUntil = 0;
    uint64_t askUntil = 0; // (a tick: the menu's key pressed once, and pressed again before this opens it)
    int rematchesSeen = 0;
    std::string line;
    void Stop(SDL_Window *window) {
        typing = false;
        SDL_StopTextInput(window);
    }

public:
    // While no match is on: what is being waited for, the match's code to give, or why the match ended
    // (hosting, --net-invite) what came of the invitation
    static std::string InvitationLine(const Netplay &net) {
        return net.Invitation() == "declined" ? net.Invited() + " declined"
               : net.Invitation() == "away"   ? net.Invited() + " couldn't be invited"
                                              : "Invited " + net.Invited();
    }
    void Wait(Hud &hud, Netplay *net, const std::string &ended, uint64_t tick) {
        static const char *const kDots[] = {"", ".", "..", "..."};
        if (!ended.empty()) {
            hud.Text(0.5f, 0.40f, 0, ended, 0xFF40FFFFu);
            hud.Text(0.5f, 0.50f, 0, "ESC: QUIT");
            return;
        }
        if (!net) {
            return;
        }
        hud.Text(0.5f, 0.40f, 0, net->waiting + kDots[(tick / 30) % 4]);
        if (net->StrictNetwork() == 1) {
            // (a strict router: the router's forward or the relay is needed, which the log says of)
            hud.Text(0.5f, 0.76f, 0, "THIS NETWORK LOOKS STRICT: THE RELAY MAY BE NEEDED", 0xFFB0B0B0u);
        }
        if (!net->code.empty()) {
            hud.Text(0.5f, 0.48f, 0, "MATCH CODE " + net->code, 0xFF78E660u);
            if (net->Listed()) {
                hud.Text(0.5f, 0.54f, 0, "IN THE LOBBY");
            }
            if (!net->Invited().empty()) {
                hud.Text(0.5f, 0.60f, 0,
                         InvitationLine(*net));
            }
        }
        hud.Text(0.5f, 0.70f, 0, "ESC: GIVE UP", 0xFFB0B0B0u);
    }

};

} // namespace port
