// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// A build with no translated code for the program's second megabyte (tools/m68k/recomp.py makes it where the game was seen to
// run code there: gen's bank_*.cpp): the interpreter runs what there is.
#include "native68k.h"

namespace neogecomp {
const NativeCode kNativeCode_bank = {nullptr, 0, nullptr, 0, nullptr, 0, 0x200000, 0, 0};
} // namespace neogecomp
