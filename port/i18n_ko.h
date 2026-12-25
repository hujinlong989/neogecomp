// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The port's words in Korean (port/i18n.h): each English text, then what it is in Korean. A text left out stays in English
// (most still are: recomp-common's own table has the shared menu's and launcher's).
#pragma once

#include "../recomp-common/i18n.h"

namespace port {

inline constexpr recomp::i18n::Entry kKorean[] = {
    {"This game also needs neogeo.zip (the Neo Geo's BIOS), with {} in it. Put neogeo.zip in the same folder as {}.", "이 게임에는 {} 파일이 들어 있는 neogeo.zip(네오지오 BIOS)도 필요합니다. neogeo.zip을 {}와(과) 같은 폴더에 넣어 주세요."},
    {"This game also needs neogeo.zip (the Neo Geo's BIOS), with {} in it. Choose neogeo.zip and {}.zip together.", "이 게임에는 {} 파일이 들어 있는 neogeo.zip(네오지오 BIOS)도 필요합니다. neogeo.zip과 {}.zip을 함께 선택해 주세요."},
};

} // namespace port
