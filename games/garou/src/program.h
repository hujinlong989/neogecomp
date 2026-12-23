// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "../../../runtime/game.h"

#include <cstdint>

namespace neogecomp::garou {

// ---- The program's banks ----
// The cartridge's program above 200000 is one of its banks, chosen by a word written to 2FFFC0; each character's
// boxes are in the bank its table (at 11A44, a long for each character) names. As the board's own SMA chip chooses it.
inline uint32_t BankBase(uint16_t select) {
    static constexpr uint32_t kOffsets[54] = {
        0x000000, 0x100000, 0x200000, 0x300000, 0x280000, 0x380000, 0x2d0000, 0x3d0000, 0x2f0000, 0x3f0000, 0x400000,
        0x500000, 0x420000, 0x520000, 0x440000, 0x540000, 0x498000, 0x598000, 0x4a0000, 0x5a0000, 0x4a8000, 0x5a8000,
        0x4b0000, 0x5b0000, 0x4b8000, 0x5b8000, 0x4c0000, 0x5c0000, 0x4c8000, 0x5c8000, 0x4d0000, 0x5d0000, 0x458000,
        0x558000, 0x460000, 0x560000, 0x468000, 0x568000, 0x470000, 0x570000, 0x478000, 0x578000, 0x480000, 0x580000,
        0x488000, 0x588000, 0x490000, 0x590000, 0x5d0000, 0x5d8000, 0x5e0000, 0x5e8000, 0x5f0000, 0x5f8000};
    static constexpr int kBits[6] = {12, 14, 6, 7, 9, 5};
    uint32_t index = 0;
    for (int bit : kBits) {
        index = index << 1 | ((select >> bit) & 1u);
    }
    return 0x100000 + (index < 54 ? kOffsets[index] : 0);
}
inline uint8_t ProgramByte(const Board &b, uint32_t address, uint32_t bank) {
    address &= 0xFFFFFF;
    const size_t at = address < 0x100000 ? address : address < 0x200000 ? address : bank + (address & 0xFFFFF);
    return at < b.program.size() ? b.program[at] : 0;
}

} // namespace neogecomp::garou
