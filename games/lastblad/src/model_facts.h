// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#pragma once

#include "../../../runtime/model.h"

namespace neogecomp::lastblad {

// The Last Blade for the model viewer (runtime/model.h). chosen: both sides have their characters and styles
const model::Description &Model(bool (*chosen)(const Board &));

} // namespace neogecomp::lastblad
