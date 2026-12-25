// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The run-and-gun games' shared features (runtime/runngun.h). All per-board state lives in Board::featureWords so save
// states, rewind, run-ahead and online rollback restore it exactly.
#include "runngun.h"
#include "arcade.h"

#include "hit_boxes.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace neogecomp::runngun {

namespace {
    Facts g_facts;

    enum Feature {
        kFreePlay,
        kStartStage,
        kWide,
        kToBoss,
        kInvincible,
        kInfHealth,
        kInfLives,
        kInfBombs,
        kInfTime,
        kStartPoint,
        kStartWeapon,
        kInfAmmo,
        kCallVehicle,
        kFeatures
    };
    int g_at[kFeatures];
    int Value(const std::vector<int> &values, Feature f) {
        const int at = g_at[f];
        return at >= 0 && static_cast<size_t>(at) < values.size() ? values[static_cast<size_t>(at)] : -1;
    }

    // Stored in Board::featureWords (saved and restored with every save state / rewind / rollback)
    enum Kept {
        kScoreAttack,     // 1 while a Score attack run is active
        kSeenGame,        // 1 once inGame() has become true in this Score attack run
        kPeakScore,       // highest P1 score seen during this Score attack run
        kBeatBest,        // 1 if this Score attack run has beaten the saved best score
        kTargetStagePlus, // Start at stage choice (stage + 1), or 0 for Off / Score attack
        kUnseenActive,    // 1 while running unseen for Begin at the stage or Score attack
        kBossSkipActive,  // 1 while running unseen through a stage to reach its boss
        kLastStagePlus,   // last stage seen + 1 (so Straight to the boss runs once per stage entry)
        kProtected,       // 1 while invincible (cheat on or running unseen to boss)
        kPointPlus,       // Start in the stage at: the place chosen (Facts::points) + 1, or 0 for its beginning
        kWeaponPlus,      // First weapon chosen + 1, or 0 for the game's own
        kAim,             // the way player 1 aims with the second stick (0, or 1 to 8 clockwise from up), and player 2
        kAim2,
        kAimTap,          // where in a tap of Shot each player's aim is (reads of the pads since it was last pressed)
        kAimTap2,
        kAimWait,         // a grenade asked for while each player's aim shoots (AimShoots)
        kAimWait2,
        kAimRead,         // each player's aim as the board last read its ports (AimsRead): the game may take its pads later
        kAimRead2,
        kWords
    };
    static_assert(kWords <= 64, "Board::featureWords holds 64");

    enum class Pending { None, BeginStage, ScoreAttack };
    Pending g_pending = Pending::None;

    bool g_bestLoaded = false;
    uint32_t g_bestScore = 0;

    std::string BestPath() {
        const std::string &dir = SavesDir();
        return dir.empty() ? std::string() : dir + "/score_attack.txt";
    }
    void LoadBest() {
        if (g_bestLoaded) {
            return;
        }
        g_bestLoaded = true;
        const std::string path = BestPath();
        if (path.empty()) {
            return;
        }
        std::ifstream file(path);
        std::string line;
        while (std::getline(file, line)) {
            unsigned long v = 0;
            if (std::sscanf(line.c_str(), "best = %lu", &v) == 1) {
                g_bestScore = static_cast<uint32_t>(v);
                return;
            }
        }
    }
    void SaveBest(uint32_t score) {
        g_bestScore = score;
        const std::string path = BestPath();
        if (path.empty()) {
            return;
        }
        std::ofstream file(path, std::ios::trunc);
        if (file) {
            file << "best = " << score << "\n";
        }
    }
    std::string FormatScore(uint32_t v) {
        std::string s = std::to_string(v);
        std::string out;
        for (size_t i = 0; i < s.size(); i++) {
            if (i > 0 && (s.size() - i) % 3 == 0) {
                out.push_back(',');
            }
            out.push_back(s[i]);
        }
        return out;
    }

    // Standard MVS backup RAM credit counter for slot 1 (0xD00034 -> backup[0x34])
    constexpr size_t kMvsCreditOffset = 0x34;

    // The second sticks as the board reads its ports, kept with its state as the BIOS keeps the buttons read then (never
    // Board::inputs later on: a frame in which the game takes its pads first would have, after rewind or a state loaded,
    // those of another frame)
    void AimsRead(NeoGeo &b) {
        b.featureWords[kAimRead] = (b.inputs[0] & kInAim) >> kInAimShift;
        b.featureWords[kAimRead2] = (b.inputs[1] & kInAim) >> kInAimShift;
    }

    void OnStart(Board &b) {
        if (g_facts.twinStick) {
            b.afterInputRead = AimsRead;
        }
        if (g_facts.start) {
            g_facts.start(b);
        }
        b.featureWords[kBossSkipActive] = 0;
        b.featureWords[kLastStagePlus] = 0;
        b.featureWords[kProtected] = 0;
        if (g_pending == Pending::ScoreAttack) {
            LoadBest();
            b.featureWords[kScoreAttack] = 1;
            b.featureWords[kSeenGame] = 0;
            b.featureWords[kPeakScore] = 0;
            b.featureWords[kBeatBest] = 0;
            b.featureWords[kTargetStagePlus] = 0;
            b.featureWords[kUnseenActive] = g_facts.unseenTo ? 1u : 0u;
            if (b.backup.size() > kMvsCreditOffset) {
                b.backup[kMvsCreditOffset] = 0;
            }
        } else if (g_pending == Pending::BeginStage) {
            b.featureWords[kScoreAttack] = 0;
            b.featureWords[kUnseenActive] = g_facts.unseenTo ? 1u : 0u;
        } else {
            b.featureWords[kUnseenActive] = 0;
        }
        g_pending = Pending::None;
    }

    // Whether a place further into the stage is chosen (its boss, or one of its checkpoints), and whether it is reached
    bool WantsPoint(const std::vector<int> &values) {
        return g_facts.atPoint ? Value(values, kStartPoint) > 0 : g_facts.bossOn && Value(values, kToBoss) > 0;
    }
    bool AtPoint(const Board &b, const std::vector<int> &values) {
        return g_facts.atPoint ? g_facts.atPoint(b, Value(values, kStartPoint) - 1) : g_facts.bossOn(b);
    }
    // Each stage, as it begins, is run on to the place chosen. Nothing but the board and the features decides it, before
    // each frame, so that online play and replays go alike
    void UpdateSkip(Board &b, const std::vector<int> &values) {
        if (!WantsPoint(values) || !g_facts.inStage || !g_facts.stage || !g_facts.inStage(b)) {
            b.featureWords[kBossSkipActive] = 0;
            b.featureWords[kLastStagePlus] = 0;
            return;
        }
        const uint32_t stageKey = static_cast<uint32_t>(g_facts.stage(b) + 1);
        if (b.featureWords[kLastStagePlus] != stageKey) {
            b.featureWords[kLastStagePlus] = stageKey;
            b.featureWords[kBossSkipActive] = 1;
        }
        if (b.featureWords[kBossSkipActive] && AtPoint(b, values)) {
            b.featureWords[kBossSkipActive] = 0;
        }
    }

    int OnUnseen(Board &b, const std::vector<int> &values) {
        const bool scoreAttack = b.featureWords[kScoreAttack] != 0;
        const bool toPoint = !scoreAttack && WantsPoint(values);
        if (b.featureWords[kUnseenActive] && g_facts.unseenTo) {
            int target = -1;
            if (!scoreAttack) {
                const int chosen = Value(values, kStartStage);
                target = chosen > 0 ? chosen - 1 : 0;
                b.featureWords[kTargetStagePlus] = static_cast<uint32_t>(target + 1);
            }
            b.featureWords[kProtected] = toPoint ? 1u : 0u;
            const int bits = g_facts.unseenTo(b, target, toPoint && !g_facts.atPoint);
            if (bits >= 0) {
                return bits;
            }
            b.featureWords[kUnseenActive] = 0;
            if (!scoreAttack) {
                UpdateSkip(b, values); // (and on from the stage's beginning, still unseen)
            }
        }
        return toPoint && b.featureWords[kBossSkipActive] && !AtPoint(b, values) ? 0 : -1;
    }

    void OnBeforeFrame(Board &b, const std::vector<int> &values) {
        if (g_facts.scenery) {
            arcade::Widescreen(b, Value(values, kWide) > 0 && g_facts.stage && g_facts.stage(b) >= 0, g_facts.scenery);
        }
        const bool scoreAttack = b.featureWords[kScoreAttack] != 0;
        if (scoreAttack) {
            b.dips |= 0x40u;
            b.featureWords[kTargetStagePlus] = 0;
            b.featureWords[kProtected] = 0;
            b.featureWords[kBossSkipActive] = 0;
            b.featureWords[kPointPlus] = 0;
            b.featureWords[kWeaponPlus] = 0;
            if (g_facts.invincible) {
                g_facts.invincible(b, false);
            }
            if (!b.featureWords[kUnseenActive]) {
                b.system &= ~(kSysCoin1 | kSysCoin2 | kSysStart2);
                if (b.featureWords[kSeenGame] && b.backup.size() > kMvsCreditOffset) {
                    b.backup[kMvsCreditOffset] = 0;
                }
            }
            return;
        }

        // MVS BIOS free play (DIP 7 clear when On)
        const int fp = Value(values, kFreePlay);
        if (fp <= 0) {
            b.dips &= ~0x40u;
        } else {
            b.dips |= 0x40u;
        }

        if (!b.featureWords[kUnseenActive]) {
            const int chosen = Value(values, kStartStage);
            b.featureWords[kTargetStagePlus] = chosen > 0 ? static_cast<uint32_t>(chosen) : 0u;
        }

        if (!b.featureWords[kUnseenActive]) {
            UpdateSkip(b, values);
        }
        b.featureWords[kPointPlus] = static_cast<uint32_t>(std::max(Value(values, kStartPoint), 0));
        b.featureWords[kWeaponPlus] = static_cast<uint32_t>(std::max(Value(values, kStartWeapon), 0));
        const bool skippingToBoss = (b.featureWords[kUnseenActive] && WantsPoint(values)) || b.featureWords[kBossSkipActive] != 0;
        const bool inv = skippingToBoss || Value(values, kInvincible) > 0;
        b.featureWords[kProtected] = inv ? 1u : 0u;

        if (g_facts.invincible) {
            g_facts.invincible(b, inv);
        }
        if ((skippingToBoss || Value(values, kInfHealth) > 0) && g_facts.infiniteHealth) {
            g_facts.infiniteHealth(b);
        }
        if ((skippingToBoss || Value(values, kInfLives) > 0) && g_facts.infiniteLives) {
            g_facts.infiniteLives(b);
        }
        if (Value(values, kInfBombs) > 0 && g_facts.infiniteBombs) {
            g_facts.infiniteBombs(b);
        }
        if ((skippingToBoss || Value(values, kInfTime) > 0) && g_facts.infiniteTime) {
            g_facts.infiniteTime(b);
        }
        if (Value(values, kInfAmmo) > 0 && g_facts.infiniteAmmo) {
            g_facts.infiniteAmmo(b);
        }
        for (int side = 0; side < 2 && Value(values, kCallVehicle) > 0 && !skippingToBoss; side++) {
            if (g_facts.inStage(b) && g_facts.asks(b, side)) {
                g_facts.callVehicle(b, side);
            }
        }
    }

    void OnAfterFrame(Board &b, const std::vector<int> &) {
        if (!b.featureWords[kScoreAttack]) {
            return;
        }
        const bool inGame = g_facts.inGame && g_facts.inGame(b);
        if (inGame) {
            b.featureWords[kSeenGame] = 1;
            if (g_facts.score) {
                const uint32_t s = g_facts.score(b);
                if (s > b.featureWords[kPeakScore]) {
                    b.featureWords[kPeakScore] = s;
                }
                LoadBest();
                if (s > g_bestScore) {
                    b.featureWords[kBeatBest] = 1;
                    SaveBest(s);
                }
            }
        } else if (b.featureWords[kSeenGame]) {
            b.featureWords[kScoreAttack] = 0;
            b.featureWords[kSeenGame] = 0;
        }
    }

    std::string OnReadout(const Board &b) {
        if (!b.featureWords[kScoreAttack]) {
            return {};
        }
        LoadBest();
        if (b.featureWords[kBeatBest]) {
            return "SCORE ATTACK - NEW BEST " + FormatScore(b.featureWords[kPeakScore]);
        }
        if (g_bestScore > 0) {
            return "SCORE ATTACK - BEST " + FormatScore(g_bestScore);
        }
        return "SCORE ATTACK - 1 CREDIT";
    }

    void OnBeginNow() {
        g_pending = Pending::BeginStage;
    }

    void OnCommand(int which) {
        g_pending = (which == 0) ? Pending::ScoreAttack : Pending::None;
    }
} // namespace

int TargetStage(const Board &b) {
    if (b.featureWords[kScoreAttack] || b.featureWords[kTargetStagePlus] == 0) {
        return -1;
    }
    return static_cast<int>(b.featureWords[kTargetStagePlus]) - 1;
}

bool InScoreAttack(const Board &b) {
    return b.featureWords[kScoreAttack] != 0;
}

bool Protected(const Board &b) {
    return b.featureWords[kProtected] != 0;
}

int SkippingTo(const Board &b) {
    return b.featureWords[kBossSkipActive] ? static_cast<int>(b.featureWords[kPointPlus]) - 1 : -1;
}

bool PointAhead(const Board &b) {
    return b.featureWords[kPointPlus] != 0 && (b.featureWords[kBossSkipActive] != 0 || b.featureWords[kLastStagePlus] == 0);
}

int ChosenPoint(const Board &b) {
    return static_cast<int>(b.featureWords[kPointPlus]) - 1;
}

void AimShoots(Board &b, int side, uint8_t &before, uint8_t &now, uint8_t taken, uint8_t grenade, bool shooting) {
    const uint32_t aim = b.featureWords[side ? kAim2 : kAim] = b.featureWords[side ? kAimRead2 : kAimRead];
    uint32_t &tap = b.featureWords[side ? kAimTap2 : kAimTap], &wait = b.featureWords[side ? kAimWait2 : kAimWait];
    if (!aim) {
        tap = wait = 0;
        return;
    }
    const auto set = [&](uint8_t bits, bool held) {
        before = static_cast<uint8_t>(held ? before | bits : before & ~bits);
        now = static_cast<uint8_t>(held ? now | bits : now & ~bits);
    };
    // A grenade is not thrown in the middle of a burst, and here one burst follows another: asked for, it has the next
    // burst wait, and is pressed as soon as this one is over (given up after half a second). `wait`: the reads still to
    // wait, the presses left once it is over above them, and whether the button is held above those
    constexpr uint32_t kMostReads = 30, kPresses = 3, kPressed = 1u << 8, kHeld = 1u << 16;
    const bool held = (now & grenade) != 0, asked = held && !(wait & kHeld);
    uint32_t reads = wait & 0xFFu, presses = (wait / kPressed) & 0xFFu;
    if (asked) {
        reads = kMostReads;
        presses = 0;
    }
    if (reads && !shooting) {
        reads = 0;
        presses = kPresses;
    }
    const bool waiting = reads != 0, throwing = presses != 0;
    reads -= waiting;
    presses -= throwing;
    wait = reads | presses * kPressed | (held ? kHeld : 0u);
    set(grenade, throwing);
    if (waiting || throwing) {
        tap = 0;
        set(kInButton1, false);
        return;
    }
    // (pressed for 3 reads and let go for 3: both games fire at their fastest, and stay in their shooting stance)
    constexpr uint32_t kTapReads = 6, kTapPressed = 3;
    bool pressed = tap < kTapPressed;
    if (pressed && !(taken & kInButton1) && ((before | now) & ~taken & (kInButton2 | kInButton3 | kInButton4))) {
        pressed = false; // (another button going down: the game takes no two at once, so Shot's next press waits for it)
    } else {
        tap = (tap + 1) % kTapReads;
    }
    set(kInButton1, pressed);
}

uint32_t Aim(const Board &b, int side) {
    return b.featureWords[side ? kAim2 : kAim];
}

int StartWeapon(const Board &b) {
    return static_cast<int>(b.featureWords[kWeaponPlus]) - 1;
}

Game MakeGame(const Facts &facts) {
    g_facts = facts;
    for (int &a : g_at) {
        a = -1;
    }
    Game game;
    const auto add = [&](Feature slot, recomp::FeatureInfo info) {
        g_at[slot] = static_cast<int>(game.features.size());
        game.features.push_back(std::move(info));
    };

    add(kFreePlay,
        {"free_play", "Game", "Free play",
         "No coins: Start begins a game, and a second player joins with their own Start. The board's own free play, its "
         "BIOS's: the game is as an arcade set to free play.",
         0, {"On", "Off"}});

    if (!facts.stages.empty()) {
        std::vector<std::string> choices = {"Off"};
        choices.insert(choices.end(), facts.stages.begin(), facts.stages.end());
        add(kStartStage,
            {"start_stage", kTrainingPage, "Start at stage",
             "A new game starts at the beginning of the stage chosen (Off: as the board). Use Begin at the stage above to "
             "jump straight there now.",
             recomp::kFeatureOwn, std::move(choices)});
    }
    if (facts.bossOn) {
        add(kToBoss,
            {"straight_to_boss", kTrainingPage, "Straight to the boss",
             "Runs the stage unseen with your player out of harm and hands over control right as the stage's boss arrives.",
             0, {}});
    }
    if (facts.atPoint && !facts.points.empty()) {
        std::vector<std::string> choices = {"Beginning"};
        choices.insert(choices.end(), facts.points.begin(), facts.points.end());
        add(kStartPoint,
            {"start_point", kTrainingPage, "Start in the stage at",
             "Every stage starts at its beginning, at a checkpoint further in, or at its boss: the way there is run unseen, "
             "and you drop in as after a lost life. With Begin at the stage, jumps there now.",
             recomp::kFeatureOwn, std::move(choices)});
    }
    if (!facts.weapons.empty()) {
        std::vector<std::string> choices = {"The game's"};
        choices.insert(choices.end(), facts.weapons.begin(), facts.weapons.end());
        add(kStartWeapon,
            {"start_weapon", "Cheats", "First weapon", "The weapon every life begins with.", recomp::kFeatureOwn, std::move(choices)});
    }
    if (facts.infiniteAmmo) {
        add(kInfAmmo, {"infinite_ammo", "Cheats", "Infinite ammo", "Special weapons never run out.", 0, {}});
    }
    if (facts.callVehicle && facts.asks && facts.vehicle && facts.vehicleButton) {
        add(kCallVehicle,
            {"call_vehicle", "Cheats", std::string("Call the ") + facts.vehicle,
             std::string(facts.vehicleButton) + " brings in the " + facts.vehicle + ", whenever there is none about.", 0, {}});
    }
    if (facts.boxes && facts.boxKinds) {
        const std::vector<recomp::FeatureInfo> boxFeatures = hitboxes::Features(facts.boxKinds);
        game.features.insert(game.features.end(), boxFeatures.begin(), boxFeatures.end());
        game.hitBoxes = facts.boxes;
    }
    if (facts.invincible) {
        add(kInvincible, {"invincible", "Cheats", "Invincibility", "Your character cannot be hit.", 0, {}});
    }
    if (facts.infiniteHealth) {
        add(kInfHealth, {"infinite_health", "Cheats", "Infinite health", "No player's health goes down.", 0, {}});
    }
    if (facts.infiniteLives) {
        add(kInfLives, {"infinite_lives", "Cheats", "Infinite lives", "A player who goes down always has another life.", 0, {}});
    }
    if (facts.infiniteBombs) {
        add(kInfBombs, {"infinite_bombs", "Cheats", "Infinite bombs", "Bombs are refilled as they are used.", 0, {}});
    }
    if (facts.infiniteTime) {
        add(kInfTime, {"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still.", 0, {}});
    }

    if (facts.twinStick) {
        // (read by the frontend, port/main.cpp: with it off the pads' bits never have an aim)
        game.features.push_back(
            {"twin_stick", "Controls", "Twin stick",
             "A gamepad's right stick shoots the way it is pushed while the left stick or the d-pad moves, each on its own. "
             "Shot still works as ever, and a vehicle's gun fires its own way. Online, each player's own choice.",
             0, {}});
    }
    if (facts.scenery) {
        add(kWide, arcade::WidescreenFeature());
    }

    if (facts.score && facts.inGame) {
        game.commands.push_back(
            {kModesPage, "Start score attack",
             "One player, one credit, no continues and no cheats, from the first stage: the board's own game, for the best "
             "score (kept beside your saves). Ends at game over or Reset game."});
        game.command = OnCommand;
        game.readout = OnReadout;
    }

    game.noCheats = InScoreAttack;
    game.start = OnStart;
    game.beforeFrame = OnBeforeFrame;
    game.afterFrame = OnAfterFrame;
    if (facts.unseenTo || facts.bossOn) {
        game.unseen = OnUnseen;
        if (facts.unseenTo && !facts.stages.empty()) {
            game.beginNow = OnBeginNow;
        }
    }
    if (facts.stage) {
        game.stage = facts.stage;
    }
    return game;
}

} // namespace neogecomp::runngun
