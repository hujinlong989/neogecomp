// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// World Heroes Perfect: its songs for a custom soundtrack (runtime/game.h, Song), in their numbers' order.
// Each is named by the stage it plays on, by the character whose ending it is, or by the screen, seen as the game is played
// or read from its program's tables (010F24 the stages', 020014 the endings'). One whose place is not known is listed as
// untitled, with its length (timed on the sound program run on its own).
#pragma once

#include "../../../runtime/game.h"

namespace neogecomp {

inline std::vector<Song> GameSongs() {
    return {
        {0x04, "railway_station", "Railway Station"},
        {0x06, "palace", "Palace"},
        {0x07, "night_street", "Night Street"},
        {0x08, "gokuu_ending", "Gokuu's Ending"},
        {0x09, "egypt", "Egypt"},
        {0x0A, "game_over", "Game Over", true},
        {0x0B, "demonstration", "Demonstration"},
        {0x0C, "harbor", "Harbor"},
        {0x0D, "shibuya", "Shibuya"},
        {0x0E, "old_japan", "Old Japan"},
        {0x0F, "ryoko_ending", "Ryoko's Ending"},
        {0x10, "continue", "Continue", true},
        {0x11, "how_to_play", "How to Play"},
        {0x12, "untitled_12", "Untitled (loops every 16 seconds)"},
        {0x13, "untitled_13", "Untitled (loops every 13 seconds)"},
        {0x14, "captain_kidd_ending", "Captain Kidd's Ending"},
        {0x15, "j_carn_ending", "J. Carn's Ending"},
        {0x16, "new_challenger", "New Challenger", true},
        {0x18, "shura_ending", "Shura's Ending"},
        {0x19, "title", "Title", true},
        {0x1A, "player_select", "Player Select"},
        {0x1B, "versus", "Versus", true},
        {0x1C, "untitled_1c", "Untitled (6 seconds)", true},
        {0x20, "ice_age", "Ice Age"},
        {0x21, "volcano", "Volcano"},
        {0x22, "rasputin_ending", "Rasputin's Ending"},
        {0x23, "jack_ending", "Jack's Ending"},
        {0x24, "jungle", "Jungle"},
        {0x25, "wasteland", "Wasteland"},
        {0x26, "fuuma_ending", "Fuuma's Ending"},
        {0x27, "neo_dio_ending", "Neo Dio's Ending"},
        {0x28, "erick_ending", "Erick's Ending"},
        {0x29, "erick_ending_2", "Erick's Ending 2"},
        {0x2A, "brocken_ending", "Brocken's Ending"},
        {0x2B, "ryofu_ending", "Ryofu's Ending", true},
        {0x30, "untitled_30", "Untitled (over a minute)"},
        {0x31, "ryoko_ending_2", "Ryoko's Ending 2"},
        {0x32, "cave", "Cave"},
        {0x33, "hanzou_ending", "Hanzou's Ending"},
        {0x34, "johnny_maximum_ending", "Johnny Maximum's Ending"},
        {0x35, "muscle_power_ending", "Muscle Power's Ending"},
        {0x36, "janne_ending", "Janne's Ending"},
        {0x37, "dragon_ending", "Dragon's Ending"},
        {0x38, "dragon_ending_2", "Dragon's Ending 2"},
        {0x39, "mudman_ending", "Mudman's Ending"},
        {0x3A, "opening", "Opening", true},
        {0x3B, "zeus_ending", "Zeus's Ending"},
    };
}

} // namespace neogecomp
