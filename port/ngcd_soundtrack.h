// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// A custom soundtrack (port/soundtrack.h) made from the player's own disc of the game's Neo Geo CD version, whose
// arranged music the CD plays from its audio tracks: each track the game's music commands play (runtime/game.h,
// CdSoundtrack: games/<id>/src/ngcd.h) is read from the disc (port/cd_audio.h), checked against its checksum, and
// written to the folder as an Ogg Vorbis file ("Track 04.ogg"), with soundtrack.ini saying which music command
// plays which file and which play once. A looping track's file says its loop in samples (its LOOPSTART and
// LOOPLENGTH tags), and where the Neo Geo CD version's music does not come back to the loop's start as the same
// music, the file has the join made in it: the second after the loop's end faded into the second after its start,
// at one loudness (CdSoundtrack::Join). The game then plays the CD's music where the cartridge's would be, started,
// looped and faded by the game itself, with the board's sound effects and voices. The disc is only read.
//
// A Sega Saturn version whose music is audio tracks too (Metal Slug's) is read the same way (CdSoundtrack::system).
//
// The launcher's "From a Neo Geo CD…" (the game's page, under Sound) runs the game with --soundtrack-from-disc.
#pragma once

#include "../runtime/game.h"

#include <functional>
#include <string>

namespace port {

// Makes the folder (made if need be; its files of an earlier one written over) from the disc image at `disc` (a cue
// sheet, a .zip holding one, or a .chd). `say`: a line for each step done. False, with `error` saying why (the
// wrong disc, a damaged one), if it could not be made.
bool MakeCdSoundtrack(const neogecomp::CdSoundtrack &cd, const std::string &disc, const std::string &folder,
                      const std::function<void(const std::string &)> &say, std::string &error);

} // namespace port
