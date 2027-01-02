// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// HarmonyOS: the game is libmain.so, loaded by SDL's OpenHarmony backend when its XComponent's surface is made, and
// its SDL_main called on a thread of its own (SDL/docs/README-harmonyos.md). What a program started elsewhere gets
// from the launcher, the app gives it here: SDL_GetPrefPath()'s folder as the current one, the ROM sets shipped in the
// app's rawfile unpacked into rom/, and the output to hilog (as port/android.cpp does adb logcat's).
#include "ohos.h"

#include "../runtime/romset.h"

#include <SDL3/SDL.h>
#include <hilog/log.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>

#include <unistd.h>

namespace port {

namespace {

// The standard output and error, a line at a time to the system's log
void ToSystemLog() {
    static int pipes[2];
    if (pipe(pipes) != 0) {
        return;
    }
    setvbuf(stdout, nullptr, _IOLBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    dup2(pipes[1], 1);
    dup2(pipes[1], 2);
    close(pipes[1]);
    std::thread([] {
        std::string line;
        char buffer[512];
        ssize_t got;
        while ((got = read(pipes[0], buffer, sizeof buffer)) > 0) {
            for (ssize_t i = 0; i < got; i++) {
                if (buffer[i] == '\n') {
                    OH_LOG_Print(LOG_APP, LOG_INFO, 0x0000, "neogeocomp", "%{public}s", line.c_str());
                    line.clear();
                } else {
                    line += buffer[i];
                }
            }
        }
    }).detach();
}

// A file shipped in the app's rawfile (SDL_IOFromFile's relative path: assets://), copied into the player's folder
// once (or again when the app is updated: the marker says which build unpacked them)
bool CopyAsset(const char *asset, const std::filesystem::path &to) {
    SDL_IOStream *in = SDL_IOFromFile(asset, "rb");
    if (!in) {
        fprintf(stderr, "ohos: no %s in the app's rawfile (%s)\n", asset, SDL_GetError());
        OH_LOG_Print(LOG_APP, LOG_WARN, 0x0000, "neogeocomp", "ohos: no %{public}s in the app's rawfile (%{public}s)",
                     asset, SDL_GetError());
        return false;
    }
    const Sint64 sourceSize = SDL_GetIOSize(in);
    if (std::filesystem::exists(to)) {
        std::error_code error;
        const std::uintmax_t have = std::filesystem::file_size(to, error);
        if (!error && sourceSize >= 0 && static_cast<Sint64>(have) == sourceSize) {
            SDL_CloseIO(in);
            return true;
        }
    }
    SDL_IOStream *out = SDL_IOFromFile(to.string().c_str(), "wb");
    if (!out) {
        fprintf(stderr, "ohos: cannot make %s (%s)\n", to.string().c_str(), SDL_GetError());
        SDL_CloseIO(in);
        return false;
    }
    char buffer[1 << 16];
    size_t got = 0;
    bool ok = true;
    while ((got = SDL_ReadIO(in, buffer, sizeof buffer)) > 0) {
        if (SDL_WriteIO(out, buffer, got) != got) {
            ok = false;
            break;
        }
    }
    SDL_CloseIO(in);
    SDL_CloseIO(out);
    if (!ok) {
        fprintf(stderr, "ohos: copying %s failed (%s)\n", asset, SDL_GetError());
        std::filesystem::remove(to);
    }
    return ok;
}

} // namespace

// The Display page's presets, shipped in the app's rawfile (assets://shaders/…, named one a line in
// assets://shaders.txt): librashader opens the .slangp and the files beside it as files, and assets are not files, so
// they are copied into the player's folder once for each build (the marker says which)
bool UnpackShaders(const std::filesystem::path &folder) {
    SDL_IOStream *list = SDL_IOFromFile("assets://shaders.txt", "rb");
    if (!list) {
        OH_LOG_Print(LOG_APP, LOG_WARN, 0x0000, "neogeocomp", "ohos: no shaders.txt in the app's rawfile (%{public}s)",
                     SDL_GetError());
        return false;
    }
    std::string manifest;
    char buffer[1 << 12];
    size_t got = 0;
    while ((got = SDL_ReadIO(list, buffer, sizeof buffer)) > 0) {
        manifest.append(buffer, got);
    }
    SDL_CloseIO(list);
    const std::filesystem::path target = folder / "shaders";
    const std::filesystem::path marker = target / ".unpacked";
    const std::string stamp = std::to_string(std::hash<std::string>{}(manifest));
    std::error_code error;
    if (std::filesystem::exists(marker, error)) {
        std::ifstream in(marker);
        std::string have((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (have == stamp) {
            return true;
        }
    }
    std::filesystem::create_directories(target, error);
    size_t copied = 0;
    for (size_t at = 0; at < manifest.size();) {
        size_t end = manifest.find('\n', at);
        if (end == std::string::npos) {
            end = manifest.size();
        }
        std::string line = manifest.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        const std::filesystem::path to = folder / line;
        std::filesystem::create_directories(to.parent_path(), error);
        if (CopyAsset(("assets://" + line).c_str(), to)) {
            copied++;
        }
    }
    std::ofstream(marker, std::ios::trunc) << stamp;
    OH_LOG_Print(LOG_APP, LOG_INFO, 0x0000, "neogeocomp", "ohos: %{public}zu shader files in %{public}s", copied,
                 target.string().c_str());
    return true;
}

void StartOnHarmonyOS() {
    static bool started = false;
    if (started) {
        return;
    }
    started = true;

    char *pref = SDL_GetPrefPath("tmcleroy", "neogeocomp-mslug");
    std::filesystem::path folder;
    if (pref) {
        folder = pref;
        SDL_free(pref);
    } else if (const char *base = SDL_GetOpenHarmonyInternalStoragePath()) {
        // (SDL_GetPrefPath needs SDL's filesystem set up: before SDL_Init, the app's own files folder and a name)
        folder = std::filesystem::path(base) / "neogeocomp-mslug";
    }
    if (folder.empty()) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, 0x0000, "neogeocomp", "ohos: no folder of the game's (%{public}s)", SDL_GetError());
        fprintf(stderr, "ohos: no folder of the game's (%s)\n", SDL_GetError());
    } else {
        std::error_code error;
        std::filesystem::create_directories(folder / "rom", error);
        std::filesystem::create_directories(folder / "saves", error);
        std::filesystem::create_directories(folder / "logs", error);
        OH_LOG_Print(LOG_APP, LOG_INFO, 0x0000, "neogeocomp", "ohos: folder %{public}s",
                     folder.string().c_str());
        if (chdir(folder.string().c_str()) != 0) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, 0x0000, "neogeocomp", "ohos: no folder %{public}s",
                         folder.string().c_str());
        }
        {
            std::error_code listingError;
            for (const auto &entry : std::filesystem::directory_iterator(folder, listingError)) {
                OH_LOG_Print(LOG_APP, LOG_INFO, 0x0000, "neogeocomp", "ohos: file %{public}s",
                             entry.path().filename().string().c_str());
            }
        }
        // The launcher's choice (the game list's Launch): launch.txt's id= line. No file: the game this build
        // was made for. The game's own facts (games/<id>/src) are all in; game_config.cpp's game.cfg too.
        {
            const std::filesystem::path launchPath = folder / "launch.txt";
            std::error_code error;
            std::uintmax_t bytes = 0;
            const bool launchExists = std::filesystem::exists(launchPath, error);
            if (launchExists) {
                bytes = std::filesystem::file_size(launchPath, error);
            }
            OH_LOG_Print(LOG_APP, LOG_INFO, 0x0000, "neogeocomp", "ohos: launch %{public}s (%{public}llu bytes)",
                         launchExists ? "found" : "none", static_cast<unsigned long long>(bytes));
            std::ifstream launch(launchPath);
            std::string line, game;
            while (std::getline(launch, line)) {
                if (line.rfind("id=", 0) == 0) {
                    game = line.substr(3);
                }
            }
            if (!game.empty()) {
                if (neogecomp::SetSelectedGame(game)) {
                    OH_LOG_Print(LOG_APP, LOG_INFO, 0x0000, "neogeocomp", "ohos: game %{public}s", game.c_str());
                } else {
                    OH_LOG_Print(LOG_APP, LOG_WARN, 0x0000, "neogeocomp", "ohos: unknown game %{public}s",
                                 game.c_str());
                }
            }
        }
        // The sets the app carries (a personal build: never distributed): mslug's and the board's BIOS, as
        // MAME's zip sets, into rom/ (port/main.cpp's default --roms folder). A launcher-chosen set is copied
        // there by ArkTS: rom/<rom_set>.zip.
        CopyAsset("roms/mslug.zip", folder / "rom" / "mslug.zip");
        CopyAsset("roms/neogeo.zip", folder / "rom" / "neogeo.zip");
        // The Display page's shaders: their presets and the files beside them, which librashader opens as files
        if (UnpackShaders(folder)) {
            const std::string shaders = (folder / "shaders").string();
            setenv("NEOGECOMP_SHADERS", shaders.c_str(), 1); // (the port's own: port/main.cpp's BuiltInShaders)
            setenv("RECOMP_SHADERS", shaders.c_str(), 1);    // (the shared folder: recomp-common/own_shaders.h)
        }
    }
    ToSystemLog();
    OH_LOG_Print(LOG_APP, LOG_INFO, 0x0000, "neogeocomp", "ohos: starting (folder %{public}s)",
                 folder.empty() ? "(none)" : folder.string().c_str());
}

} // namespace port
