// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp (the disc reading after satrecomp's port/disc_image.cpp).
//
// A CD's music: the audio tracks of a disc image the player dumped, read whole as samples. The image is a cue sheet
// and the files it names beside it; a .zip (or .7z) holding the cue sheet and its files, read in place; or a .chd
// (MAME's compressed disc image, read with libchdr). A track is from its index 01, where a CD player starts it (a
// pause stored ahead of it is not part of it), to where the next track's pause or start is, or its file ends: the
// samples Redump's checksums are of.
#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace port {

class CdAudio {
public:
    struct Track {
        int number = 0;
        bool audio = false;
        uint64_t sectors = 0; // (2352 bytes: 588 stereo samples)
    };

    CdAudio();
    ~CdAudio();
    // False, with `error` saying why, if it is not a disc image this reads (or its files are not there)
    bool Open(const std::string &path, std::string &error);
    const std::vector<Track> &Tracks() const {
        return m_tracks;
    }
    const Track *Find(int number) const;
    // An audio track's samples, left and right, 16-bit, as the disc has them. False if it cannot be read. (From any
    // thread: one read at a time, as the disc's file, the archive's and libchdr's are each one)
    bool Read(int number, std::vector<int16_t> &samples) const;

private:
    struct Source;
    struct Chd;
    struct Place {
        int source = -1;    // (the cue sheet's file; -1: the .chd)
        uint64_t at = 0;    // its first byte in the file (a .chd: its first frame)
    };
    bool OpenCue(const std::string &text, std::string &error);
    bool OpenChd(const std::string &path, std::string &error);
    std::vector<Track> m_tracks;
    std::vector<Place> m_places; // (one a track)
    std::vector<std::unique_ptr<Source>> m_sources;
    std::unique_ptr<Chd> m_chd;
    // (the cue sheet's files, found by name: on disk beside it, or in the archive holding it)
    std::string m_folder;
    struct Archived;
    std::unique_ptr<Archived> m_archive;
    mutable std::mutex m_lock;
};

} // namespace port
