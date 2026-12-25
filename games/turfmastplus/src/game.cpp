// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Turf Masters Plus: its facts are those of the game it is made from (games/turfmast/src), whose work RAM it
// keeps and whose code is where it was. Its own are here: the menu it opens at power-on, whose cheats are the Training mode
// page's here (the same hooks do them in both games), and Double Yardage.
//
// Work RAM notes (from the hack's 68000 code):
//   0x1000F4 (u8) : its menu's cheats, a bit each (left 0: the hooks do that); 0x1000F5 (u8) the first hole, from 1
//   0x1000F6 (u8) : bit 0, Double Yardage: read by every shot, the title and the score tables (each has its own)
//
// (the music of its own menu, a number the game has nothing at)
#define NEOGECOMP_SONG_21 "options_menu", "Options Menu", true

#define ThisGame TurfmastGame
#include "../../turfmast/src/game.cpp"
#undef ThisGame

namespace neogecomp {

namespace {
    constexpr uint32_t kMenuPc = 0x0CDBBC;     // the menu is about to be drawn: the scores are in, the first hole is 1
    constexpr uint32_t kMenuLeftPc = 0x0CDD50; // ... and has been left: the score tables for its Double Yardage come next
    constexpr uint32_t kOptions = 0x1000F6;
    enum { kSkipMenu = 56, kDoubleYardage }; // (Board::featureWords, after turfmast's)

    bool MenuOpens(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint8_t options = static_cast<uint8_t>(Byte(b, kOptions) & ~1u);
        SetByte(b, kOptions, static_cast<uint8_t>(options | (b.featureWords[kDoubleYardage] ? 1u : 0u)));
        if (!b.featureWords[kSkipMenu]) {
            return false;
        }
        c.pc = kMenuLeftPc;
        return true;
    }
} // namespace

const Game &ThisGame();
const Game &ThisGame() {
    static const Game game = [] {
        Game g = TurfmastGame();
        static size_t at = 0;
        at = g.features.size();
        g.features.push_back({"double_yardage", "Game", "Double Yardage",
                              "The Neo Geo CD version's option: every shot but a putt goes twice as far. Its scores are kept in tables of their "
                              "own. Used when the game starts again.",
                              0, {}});
        g.features.push_back({"hack_menu", "Game", "The hack's own menu",
                              "Neo Turf Masters Plus opens a menu of its cheats at power-on. They are on the Training mode page here, so it is "
                              "passed over. Shown: as the hack has it.",
                              0, {"Passed over", "Shown"}});
        static const auto start = g.start;
        g.start = [](Board &b) {
            start(b);
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kMenuPc, "the hack's menu", MenuOpens);
            }
        };
        static const auto before = g.beforeFrame;
        g.beforeFrame = [](Board &b, const std::vector<int> &values) {
            b.featureWords[kDoubleYardage] = at < values.size() && values[at] > 0;
            b.featureWords[kSkipMenu] = !(at + 1 < values.size() && values[at + 1] > 0);
            before(b, values);
        };
        return g;
    }();
    return game;
}

} // namespace neogecomp
