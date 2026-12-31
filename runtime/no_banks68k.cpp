// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// A build with no translated code for the banks of a program of more than two megabytes (tools/m68k/recomp.py makes it where the
// game was seen to run code there: gen's bank0_*.cpp to bank7_*.cpp and banks_table.cpp): the interpreter runs what there is.
#include "native68k.h"

namespace neogecomp {
const NativeCode *const kNativeCode_banks[kCodeBanks] = {};
} // namespace neogecomp
