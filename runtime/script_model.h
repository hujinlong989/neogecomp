// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The model viewer (runtime/model.h) for the games whose animations are scripts: a list of commands the game goes through,
// some of which show a picture and some wait. The game says where each script begins and turns one into steps; what is here
// numbers the steps as the viewer's frames and leaves out a script met twice.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "model.h"

#include <algorithm>
#include <vector>

namespace neogecomp::model {
inline namespace NEOGECOMP_ONE_GAME {

// What a script shows, a step a picture
template <class Step> struct Shown {
    std::vector<Step> steps; // (Step: its pictures, and `time`, in the game's frames)
    int round = -1;          // the step it goes round to after the last (-1: it ends)
};

inline uint32_t RomLong(const Board &b, uint32_t at) {
    return at + 3 < b.program.size() ? static_cast<uint32_t>(b.program[at] << 24 | b.program[at + 1] << 16 | b.program[at + 2] << 8 | b.program[at + 3]) : 0;
}
inline uint32_t RomWord(const Board &b, uint32_t at) {
    return at + 1 < b.program.size() ? static_cast<uint32_t>(b.program[at] << 8 | b.program[at + 1]) : 0;
}

// The script a table names, 0: none. The table goes on to the first of its own scripts (or `most` entries).
inline uint32_t ScriptIn(const Board &b, uint32_t table, int index, int most) {
    const uint32_t mine = table + 4u * static_cast<uint32_t>(index);
    uint32_t end = table + 4u * static_cast<uint32_t>(most);
    for (uint32_t n = table; n < end && n <= mine; n += 4) {
        if (const uint32_t script = RomLong(b, n); script > table) {
            end = std::min(end, script);
        }
    }
    const uint32_t script = mine + 4 <= end ? RomLong(b, mine) : 0;
    return script > 0x400 && script < b.program.size() && !(script & 1) ? script : 0;
}

// ScriptOf(board, character, list, index): where a script begins, 0: none. Expand(board, character, at): what it shows.
template <class Step, uint32_t (*ScriptOf)(const Board &, int, int, int), Shown<Step> (*Expand)(const Board &, int, uint32_t), int Lists, int PerList>
struct Scripts {
    static_assert(Lists * PerList <= 0x1000);

    static const Shown<Step> &Of(const Board &b, int character, int action) {
        static Shown<Step> shown;
        static int of = -1;
        if (const int whole = character << 16 | action; of != whole) {
            of = whole;
            const uint32_t script = ScriptOf(b, character, action / PerList, action % PerList);
            shown = script ? Expand(b, character, script) : Shown<Step>{};
        }
        return shown;
    }
    static uint32_t Frame(int action, int step) {
        return 0x1000000u | static_cast<uint32_t>(action) << 12 | static_cast<uint32_t>(step);
    }
    static Step StepOf(const Board &b, int character, uint32_t frame) {
        const auto &s = Of(b, character, static_cast<int>(frame >> 12 & 0xFFF));
        return (frame & 0xFFF) < s.steps.size() ? s.steps[frame & 0xFFF] : Step{};
    }
    static uint32_t AnimationAt(const Board &b, int character, int list, int index) {
        const uint32_t script = index < PerList ? ScriptOf(b, character, list, index) : 0;
        if (!script) {
            return 0;
        }
        const int action = list * PerList + index;
        for (int before = 0; before < action; before++) {
            if (ScriptOf(b, character, before / PerList, before % PerList) == script) {
                return 0; // (the same script under another number)
            }
        }
        return Of(b, character, action).steps.empty() ? 0 : Frame(action, 0);
    }
    static int FrameTime(const Board &b, int character, uint32_t frame) {
        return std::max(StepOf(b, character, frame).time, 1);
    }
    static uint32_t NextFrame(const Board &b, int character, uint32_t frame) {
        const int action = static_cast<int>(frame >> 12 & 0xFFF), next = static_cast<int>(frame & 0xFFF) + 1;
        const auto &s = Of(b, character, action);
        return next < static_cast<int>(s.steps.size()) ? Frame(action, next) : s.round >= 0 ? Frame(action, s.round) : 0;
    }
    static void Fill(Description &d) {
        d.lists = Lists;
        d.perList = PerList;
        d.animationAt = AnimationAt;
        d.frameTime = FrameTime;
        d.nextFrame = NextFrame;
    }
};

// One picture held to the end is over there, for the viewer to begin it again
template <class Step> void EndIfHeld(Shown<Step> &s) {
    const auto &steps = s.steps;
    if (s.round >= static_cast<int>(steps.size())) {
        s.round = -1;
    }
    if (s.round <= 0) {
        return;
    }
    for (size_t n = static_cast<size_t>(s.round); n < steps.size(); n++) {
        if (!steps[n].Same(steps.back())) {
            return;
        }
    }
    s.round = -1;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::model
