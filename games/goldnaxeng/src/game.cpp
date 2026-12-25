// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#include "../../../runtime/game.h"

namespace neogecomp {
const Game &ThisGame() {
    static const Game game;
    return game;
}
} // namespace neogecomp
