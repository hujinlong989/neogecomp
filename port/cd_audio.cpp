// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp (the disc reading after satrecomp's port/disc_image.cpp).
#include "cd_audio.h"

#include "../recomp-common/archive.h"

#include <libchdr/chd.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace port {

namespace {

constexpr uint32_t kSector = 2352;

std::string Lower(std::string text) {
    for (char &ch : text) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}
// A name's last part ("a/b\\c.bin" -> "c.bin"), as a cue sheet made on Windows or in an archive may give it
std::string LastPart(const std::string &name) {
    const size_t slash = name.find_last_of("/\\");
    return slash == std::string::npos ? name : name.substr(slash + 1);
}
std::filesystem::path Path(const std::string &text) {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

// A plain file, read where asked
class DiskFile : public recomp::ArchiveFile {
public:
    explicit DiskFile(FILE *f) : m_f(f) {
#ifdef _WIN32
        _fseeki64(m_f, 0, SEEK_END);
        size = static_cast<uint64_t>(_ftelli64(m_f));
#else
        fseeko(m_f, 0, SEEK_END);
        size = static_cast<uint64_t>(ftello(m_f));
#endif
    }
    ~DiskFile() override {
        fclose(m_f);
    }
    bool ReadAt(uint64_t at, uint8_t *out, size_t count) override {
#ifdef _WIN32
        const bool there = _fseeki64(m_f, static_cast<int64_t>(at), SEEK_SET) == 0;
#else
        const bool there = fseeko(m_f, static_cast<off_t>(at), SEEK_SET) == 0;
#endif
        return there && fread(out, 1, count, m_f) == count;
    }

private:
    FILE *m_f;
};

FILE *OpenRead(const std::filesystem::path &path) {
#ifdef _WIN32
    return _wfopen(path.c_str(), L"rb");
#else
    return fopen(path.c_str(), "rb");
#endif
}

} // namespace

struct CdAudio::Source {
    std::unique_ptr<recomp::ArchiveFile> file;
};

struct CdAudio::Archived {
    recomp::Archive archive;
};

// A .chd: CD frames of 2448 bytes (a sector's 2352, then 96 of subcode), several to a hunk. Each track's frames
// start at a multiple of 4 frames; its samples are big-endian.
struct CdAudio::Chd {
    static constexpr uint32_t kFrameBytes = 2448;
    chd_file *file = nullptr;
    FILE *disc = nullptr; // (opened here, so that a name in any script opens on Windows too; libchdr only reads it)
    uint32_t hunkBytes = 0, framesPerHunk = 0, hunks = 0;
    ~Chd() {
        if (file) {
            chd_close(file);
        }
        if (disc) {
            fclose(disc);
        }
    }
};

CdAudio::CdAudio() = default;
CdAudio::~CdAudio() = default;

const CdAudio::Track *CdAudio::Find(int number) const {
    for (const Track &track : m_tracks) {
        if (track.number == number) {
            return &track;
        }
    }
    return nullptr;
}

bool CdAudio::Open(const std::string &path, std::string &error) {
    m_tracks.clear();
    m_places.clear();
    m_sources.clear();
    m_chd.reset();
    m_archive.reset();
    const std::string ending = Lower(Path(path).extension().string());
    if (ending == ".chd") {
        return OpenChd(path, error);
    }
    if (ending == ".cue") {
        std::ifstream in(Path(path), std::ios::binary);
        if (!in) {
            error = "It can't be read.";
            return false;
        }
        std::stringstream text;
        text << in.rdbuf();
        const auto folder = Path(path).parent_path().u8string();
        m_folder = folder.empty() ? std::string(".") : std::string(folder.begin(), folder.end());
        return OpenCue(text.str(), error);
    }
    auto archived = std::make_unique<Archived>();
    if (archived->archive.Open(path)) {
        const recomp::Archive::Entry *cue = nullptr;
        int cues = 0;
        for (const recomp::Archive::Entry &e : archived->archive.entries) {
            if (Lower(Path(e.name).extension().string()) == ".cue") {
                cue = &e;
                cues++;
            }
        }
        if (cues != 1) {
            error = cues ? "It holds more than one disc's cue sheet." : "It holds no cue sheet (.cue).";
            return false;
        }
        std::vector<uint8_t> text;
        if (!archived->archive.Read(*cue, text)) {
            error = "Its cue sheet can't be unpacked.";
            return false;
        }
        m_archive = std::move(archived);
        return OpenCue(std::string(text.begin(), text.end()), error);
    }
    error = "Choose the disc's .cue sheet (its .bin files beside it), a .zip holding them, or a .chd.";
    return false;
}

// The cue sheet: FILE lines name the files; under each, TRACK lines with the track's kind and INDEX lines with where
// in the file its pause (index 0) and its start (index 1) are, as minutes:seconds:frames
bool CdAudio::OpenCue(const std::string &text, std::string &error) {
    struct Pending {
        Track track;
        int source = -1;
        int64_t pause = -1, start = -1; // (sectors into its file)
    };
    std::vector<Pending> pending;
    std::istringstream lines(text);
    std::string line;
    int source = -1;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::istringstream in(line);
        std::string word;
        in >> word;
        word = Lower(word);
        if (word == "file") {
            const size_t open = line.find('"'), close = line.rfind('"');
            std::string name;
            if (open != std::string::npos && close > open) {
                name = line.substr(open + 1, close - open - 1);
            } else {
                in >> name;
            }
            auto opened = std::make_unique<Source>();
            const std::string want = Lower(LastPart(name));
            if (m_archive) {
                for (const recomp::Archive::Entry &e : m_archive->archive.entries) {
                    if (Lower(LastPart(e.name)) == want) {
                        opened->file = m_archive->archive.OpenFile(e);
                        break;
                    }
                }
            } else {
                FILE *f = OpenRead(Path(m_folder) / Path(name));
                if (!f) { // (a name in another case than the file's)
                    std::error_code ec;
                    for (const auto &entry : std::filesystem::directory_iterator(Path(m_folder), ec)) {
                        const auto found = entry.path().filename().u8string();
                        if (Lower(std::string(found.begin(), found.end())) == want) {
                            f = OpenRead(entry.path());
                            break;
                        }
                    }
                }
                if (f) {
                    opened->file = std::make_unique<DiskFile>(f);
                }
            }
            if (!opened->file) {
                error = "Its file " + LastPart(name) + " isn't beside its cue sheet.";
                return false;
            }
            m_sources.push_back(std::move(opened));
            source = static_cast<int>(m_sources.size()) - 1;
        } else if (word == "track") {
            Pending p;
            std::string kind;
            in >> p.track.number >> kind;
            p.track.audio = Lower(kind) == "audio";
            p.source = source;
            pending.push_back(p);
        } else if (word == "index" && !pending.empty()) {
            int index = 0;
            unsigned minutes = 0, seconds = 0, frames = 0;
            char colon = 0;
            in >> index >> minutes >> colon >> seconds >> colon >> frames;
            const int64_t at = (static_cast<int64_t>(minutes) * 60 + seconds) * 75 + frames;
            if (index == 0) {
                pending.back().pause = at;
            } else if (index == 1) {
                pending.back().start = at;
            }
        }
    }
    if (pending.empty()) {
        error = "Its cue sheet has no tracks.";
        return false;
    }
    for (size_t i = 0; i < pending.size(); i++) {
        const Pending &p = pending[i];
        if (p.source < 0 || p.start < 0) {
            error = "Its cue sheet's track " + std::to_string(p.track.number) + " has no start (INDEX 01).";
            return false;
        }
        // (it ends where the next track in its file has its pause or its start, or where the file does)
        uint64_t end = m_sources[static_cast<size_t>(p.source)]->file->size / kSector;
        if (i + 1 < pending.size() && pending[i + 1].source == p.source) {
            end = static_cast<uint64_t>(pending[i + 1].pause >= 0 ? pending[i + 1].pause : pending[i + 1].start);
        }
        Track track = p.track;
        track.sectors = end > static_cast<uint64_t>(p.start) ? end - static_cast<uint64_t>(p.start) : 0;
        m_tracks.push_back(track);
        m_places.push_back({p.source, static_cast<uint64_t>(p.start) * kSector});
    }
    return true;
}

// A .chd's tracks, from its metadata (one entry a track, as chdman writes them):
//   TRACK:1 TYPE:MODE1_RAW SUBTYPE:NONE FRAMES:12345 PREGAP:0 PGTYPE:MODE1 PGSUB:NONE POSTGAP:0
// FRAMES counts the frames the file holds of the track: its pause too when PGTYPE begins with V (the pause's
// sectors were in the dump), not when it was only said (silence the file does not hold).
bool CdAudio::OpenChd(const std::string &path, std::string &error) {
    auto chd = std::make_unique<Chd>();
    chd->disc = OpenRead(Path(path));
    if (!chd->disc || chd_open_file(chd->disc, CHD_OPEN_READ, nullptr, &chd->file) != CHDERR_NONE) {
        chd->file = nullptr;
        error = "It isn't a .chd that can be read.";
        return false;
    }
    const chd_header *header = chd_get_header(chd->file);
    chd->hunkBytes = header->hunkbytes;
    chd->hunks = header->totalhunks;
    chd->framesPerHunk = header->hunkbytes / Chd::kFrameBytes;
    if (chd->framesPerHunk == 0 || header->hunkbytes % Chd::kFrameBytes != 0) {
        error = "It isn't a CD's .chd.";
        return false;
    }
    uint64_t frame = 0;
    for (uint32_t index = 0;; index++) {
        char text[256] = {};
        uint32_t length = 0;
        if (chd_get_metadata(chd->file, CDROM_TRACK_METADATA2_TAG, index, text, sizeof text - 1, &length, nullptr, nullptr) !=
                CHDERR_NONE &&
            chd_get_metadata(chd->file, CDROM_TRACK_METADATA_TAG, index, text, sizeof text - 1, &length, nullptr, nullptr) !=
                CHDERR_NONE) {
            break;
        }
        text[std::min<uint32_t>(length, sizeof text - 1)] = 0;
        int number = 0, frames = 0, pregap = 0, postgap = 0;
        char type[32] = {}, subtype[32] = {}, pregapType[32] = {}, pregapSub[32] = {};
        const int got = sscanf(text, "TRACK:%d TYPE:%31s SUBTYPE:%31s FRAMES:%d PREGAP:%d PGTYPE:%31s PGSUB:%31s POSTGAP:%d",
                               &number, type, subtype, &frames, &pregap, pregapType, pregapSub, &postgap);
        if (got < 4 || frames <= 0 || pregap < 0) {
            error = "Its list of tracks can't be read.";
            return false;
        }
        const uint64_t held = got >= 6 && pregapType[0] == 'V' ? static_cast<uint64_t>(std::min(pregap, frames)) : 0;
        Track track;
        track.number = number;
        track.audio = std::string(type) == "AUDIO";
        track.sectors = static_cast<uint64_t>(frames) - held;
        m_tracks.push_back(track);
        m_places.push_back({-1, frame + held});
        frame += (static_cast<uint64_t>(frames) + 3) / 4 * 4;
    }
    if (m_tracks.empty() || frame > static_cast<uint64_t>(chd->hunks) * chd->framesPerHunk) {
        m_tracks.clear();
        m_places.clear();
        error = "Its list of tracks can't be read.";
        return false;
    }
    m_chd = std::move(chd);
    return true;
}

bool CdAudio::Read(int number, std::vector<int16_t> &samples) const {
    size_t which = 0;
    while (which < m_tracks.size() && m_tracks[which].number != number) {
        which++;
    }
    if (which == m_tracks.size() || !m_tracks[which].audio) {
        return false;
    }
    const Track &track = m_tracks[which];
    const Place &place = m_places[which];
    std::lock_guard<std::mutex> hold(m_lock);
    samples.assign(static_cast<size_t>(track.sectors) * kSector / 2, 0);
    uint8_t *out = reinterpret_cast<uint8_t *>(samples.data());
    if (place.source >= 0) {
        if (!m_sources[static_cast<size_t>(place.source)]->file->ReadAt(place.at, out, static_cast<size_t>(track.sectors) * kSector)) {
            return false;
        }
    } else {
        Chd &chd = *m_chd;
        std::vector<uint8_t> hunk(chd.hunkBytes);
        uint32_t have = UINT32_MAX;
        for (uint64_t s = 0; s < track.sectors; s++) {
            const uint64_t frame = place.at + s;
            const uint32_t h = static_cast<uint32_t>(frame / chd.framesPerHunk);
            if (h != have) {
                if (h >= chd.hunks || chd_read(chd.file, h, hunk.data()) != CHDERR_NONE) {
                    return false;
                }
                have = h;
            }
            const uint8_t *at = hunk.data() + (frame % chd.framesPerHunk) * Chd::kFrameBytes;
            uint8_t *to = out + s * kSector;
            for (uint32_t i = 0; i < kSector; i += 2) { // (to little-endian, as a .bin holds them)
                to[i] = at[i + 1];
                to[i + 1] = at[i];
            }
        }
    }
    // (the samples are little-endian on the disc: on a big-endian machine, turned round)
    const uint16_t probe = 1;
    if (*reinterpret_cast<const uint8_t *>(&probe) == 0) {
        for (int16_t &v : samples) {
            const uint16_t u = static_cast<uint16_t>(v);
            v = static_cast<int16_t>(static_cast<uint16_t>(u << 8 | u >> 8));
        }
    }
    return true;
}

} // namespace port
