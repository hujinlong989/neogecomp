// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "../../../runtime/colours.h"
#include "../../../runtime/model.h"

namespace neogecomp::lastbld2 {

// The player select's object, or 0 away from the select: made where the game has room, which isn't the same place on every
// way there (107C00 in the original, 104200 in the retranslation's training session). What it holds, from its start: a byte
// for each side, 1 once it has its character, then its style; and the select's clock
uint32_t Select(const Board &b);
constexpr uint32_t kSelectCharacter = 0xF0, kSelectStyle = 0xF4, kSelectClock = 0x100;
// Whether a side has made the choice at kSelectCharacter or kSelectStyle
bool Selected(const Board &b, uint32_t choice, int player);

// The Last Blade 2 for the model viewer (runtime/model.h)
const model::Description &Model();
// Its characters' colours (runtime/colours.h)
const colours::Description &Colours();

} // namespace neogecomp::lastbld2
