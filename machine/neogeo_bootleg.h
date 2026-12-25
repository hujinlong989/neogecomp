// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// How the bootleg cartridges' files are put in order (machine/neogeo_bootleg.cpp).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace neogecomp::bootleg {

// A bootleg's program put in the order the 68000 sees it: `kind` is game.cfg's `cart` ("svcplus", "svcsplus", "kog",
// "kf2k3upl", "kf2k2mp2"). False: another kind, or too short for it, or it does not come out a cartridge's program
bool Program(const std::string &kind, std::vector<uint8_t> &program);
// The fix tiles: each tile's two halves changed over, or two bits of every byte
void FixHalves(std::vector<uint8_t> &fix);
void FixBits(std::vector<uint8_t> &fix);
// The sprites: each tile's two halves changed over, or the tiles moved about within each 16
void SpriteHalves(std::vector<uint8_t> &sprites);
void SpriteTiles(std::vector<uint8_t> &sprites);
// The two bytes of every word changed over, and the two 64 KB of a sound program
void SwapBytes(std::vector<uint8_t> &data);
void SoundHalves(std::vector<uint8_t> &m1);

} // namespace neogecomp::bootleg
