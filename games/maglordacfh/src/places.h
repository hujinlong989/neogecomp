// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Magician Lord: Again Changes from Hell: where each place the maglord sources name (At) is in this program. Each was found by the code
// that uses it, the same in both programs; the two players' blocks are places in work RAM, which the hack moved.
#pragma once
#include <cstdint>

namespace neogecomp {
// places: begin
constexpr uint32_t kPlaces[][2] = {
    {0x00C07A, 0x00C07C},
    {0x014D5E, 0x014A26},
    {0x03F4FC, 0x03F5FE},
    {0x103B00, 0x103C00},
    {0x103C00, 0x103C80},
};
// places: end
} // namespace neogecomp
#define NEOGECOMP_PLACES
