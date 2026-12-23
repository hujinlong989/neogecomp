// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp; from cps2recomp: https://github.com/tmcleroy/cps2recomp
// A file's whole contents
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace neogecomp {

// A file opened by its path as the port keeps paths, UTF-8 text: on Windows by its wide name (its fopen reads a name in the
// system's code page, so nothing under a user's folder with an accent in its name would open)
inline FILE *OpenFile(const std::string &path, const char *mode) {
#ifdef _WIN32
    return _wfopen(std::filesystem::path(std::u8string(path.begin(), path.end())).c_str(), std::wstring(mode, mode + std::strlen(mode)).c_str());
#else
    return fopen(path.c_str(), mode);
#endif
}

// A file written whole beside its place put there, over the one before. (Not std::rename: on Windows that fails where
// there is a file already, so only the first of a game's saves would ever be kept)
inline bool ReplaceFileWith(const std::string &fresh, const std::string &path) {
    std::error_code error;
    std::filesystem::rename(std::filesystem::path(std::u8string(fresh.begin(), fresh.end())),
                            std::filesystem::path(std::u8string(path.begin(), path.end())), error);
    return !error;
}

inline bool ReadWholeFile(const std::string &path, std::vector<uint8_t> &data) {
    FILE *f = OpenFile(path, "rb");
    if (!f) {
        return false;
    }
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    data.resize(size > 0 ? static_cast<size_t>(size) : 0);
    const size_t got = fread(data.data(), 1, data.size(), f);
    fclose(f);
    return got == data.size();
}

} // namespace neogecomp
