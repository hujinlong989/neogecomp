// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#include "disc_scan.h"

#include "cd_audio.h"
#include "data_disc.h"

#include <algorithm>
#include <filesystem>

namespace port {

namespace {

std::filesystem::path Path(const std::string &text) {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}
std::string Text(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return std::string(text.begin(), text.end());
}
std::string Ending(const std::filesystem::path &path) {
    std::string text = Text(path.extension());
    for (char &ch : text) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}
bool IsArchive(const std::string &ending) {
    return ending == ".zip" || ending == ".7z";
}

} // namespace

const std::vector<KnownDisc> &KnownDiscs() {
    static const std::vector<KnownDisc> discs = {
#include "../runtime/soundtrack_discs.inc"
    };
    return discs;
}

const KnownDisc *WhichDisc(const std::string &path, std::string &error) {
    error.clear();
    const std::string ending = Ending(Path(path));
    std::string cdWhy, dataWhy;
    if (ending != ".iso") {
        CdAudio cd;
        if (cd.Open(path, cdWhy)) {
            for (const KnownDisc &disc : KnownDiscs()) {
                const bool same = !disc.tracks.empty() && std::all_of(disc.tracks.begin(), disc.tracks.end(), [&](const KnownDisc::Track &t) {
                    const CdAudio::Track *track = cd.Find(t.number);
                    return track && track->audio && track->sectors == t.sectors;
                });
                if (same) {
                    return &disc;
                }
            }
            return nullptr;
        }
    }
    if (ending == ".iso" || ending == ".zip" || ending == ".chd") {
        DataDisc data;
        if (data.Open(path, dataWhy)) {
            for (const KnownDisc &disc : KnownDiscs()) {
                DataDisc::File file;
                if (!disc.files.empty() && std::all_of(disc.files.begin(), disc.files.end(), [&](const char *name) { return data.Find(name, file); })) {
                    return &disc;
                }
            }
            return nullptr;
        }
    }
    error = ending == ".cue" ? cdWhy : ending == ".7z" ? cdWhy : dataWhy;
    return nullptr;
}

bool FindDiscs(const std::string &folder, const std::function<void(const std::string &)> &say, std::string &error) {
    constexpr int kDeepest = 8;
    std::error_code ec;
    std::filesystem::recursive_directory_iterator at(Path(folder), std::filesystem::directory_options::skip_permission_denied, ec), end;
    if (ec) {
        error = "The folder can't be read.";
        return false;
    }
    std::vector<std::filesystem::path> images;
    while (at != end) {
        const std::filesystem::path path = at->path();
        const bool hidden = Text(path.filename()).rfind('.', 0) == 0; // (macOS's "._" files among them)
        std::error_code ignored;
        if (at->is_directory(ignored)) {
            if (hidden || at.depth() >= kDeepest) {
                at.disable_recursion_pending();
            }
        } else if (!hidden) {
            const std::string ending = Ending(path);
            if (ending == ".cue" || ending == ".chd" || ending == ".iso" || IsArchive(ending)) {
                images.push_back(path);
            }
        }
        at.increment(ec);
        if (ec) {
            break; // (a folder that went away: what was found is looked at)
        }
    }
    std::sort(images.begin(), images.end());
    for (size_t i = 0; i < images.size(); i++) {
        const std::string path = Text(images[i]);
        say("look\t" + std::to_string(i + 1) + "\t" + std::to_string(images.size()) + "\t" + Text(images[i].filename()));
        std::string why;
        if (const KnownDisc *disc = WhichDisc(path, why)) {
            say(std::string("disc\t") + disc->name + "\t" + path);
        } else if (!why.empty() && !IsArchive(Ending(images[i]))) {
            say("bad\t" + path + "\t" + why);
        }
    }
    return true;
}

} // namespace port
