// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// Which of the discs the games' soundtracks are made from (runtime/soundtrack_discs.inc, every game's) are in a folder of
// the player's, and in the folders inside it: a CD known by its music tracks' lengths, a PlayStation 2 disc by the files
// that hold its music, whatever the images are called. Images: .cue, .chd, .iso, .zip and .7z, only read. The launcher's
// Soundtracks from discs (Tools) runs any one game with --soundtrack-discs-in FOLDER for it.
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace port {

struct KnownDisc {
    const char *system; // "Neo Geo CD", "Sega Saturn", "PlayStation 2"
    const char *name;   // (as the games' game.cfg has it: cd_soundtrack, ps2_soundtrack)
    struct Track {
        int number;
        unsigned sectors;
    };
    std::vector<Track> tracks;
    std::vector<const char *> files;
};
const std::vector<KnownDisc> &KnownDiscs();

// The disc an image is, or nullptr; `error`: why it can't be read, if it can't ("" when it is only another disc)
const KnownDisc *WhichDisc(const std::string &path, std::string &error);

// A line for each step, its parts apart by tabs:
//   look N TOTAL FILE      the image being opened
//   disc NAME PATH         one of the discs (the same one again, if the folder has it twice)
//   bad PATH WHY           a disc image that can't be read (an archive that is none is passed over)
// False, with `error`, if the folder can't be read.
bool FindDiscs(const std::string &folder, const std::function<void(const std::string &)> &say, std::string &error);

} // namespace port
