// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The games whose stages this program's game can be fought on (guest.h): the build's list, guests.inc (CMakeLists.txt)
#include "guest.h"

namespace neogecomp {

#define GUEST(id) const Game &ThisGame_##id();
#include "guests.inc"
#undef GUEST

namespace guest {
    const std::vector<Entry> &Entries() {
        static const std::vector<Entry> entries = {
#define GUEST(id) {#id, ThisGame_##id},
#include "guests.inc"
#undef GUEST
        };
        return entries;
    }
} // namespace guest

} // namespace neogecomp
