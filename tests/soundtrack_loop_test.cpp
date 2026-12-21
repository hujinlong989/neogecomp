// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// Where a custom soundtrack's files repeat (port/soundtrack.h): whole, without the silence at their ends, or by a
// loop of their own. The files are made here, each sample's loudness its place in the file, so a repeat is checked to
// the sample. No game data. Built only when asked for (ninja soundtrack-loop-test).
//
// soundtrack-loop-test FILE...: the loop points read from sound files; that each place gone to is the right one; and,
// played as a song over three repeats, that every sample is and how long the slowest frame took.
#include "../machine/neogeo.h"
#include "../port/decoders.h"
#include "../port/soundtrack.h"
#include "../runtime/game.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <thread>

namespace {

constexpr int kRate = 8000;
const neogecomp::Song kSongs[] = {{0x21, "theme", "Theme", false}, {0x22, "fanfare", "Fanfare", true}};
int failed = 0;

void Expect(bool good, const std::string &what) {
    printf("%s: %s\n", good ? "ok" : "FAIL", what.c_str());
    failed += !good;
}

// A WAV: `lead` silent samples, `sound` that count up, `tail` silent; with a sampler loop when `to` is set (its last sample)
void WriteWav(const std::filesystem::path &path, int lead, int sound, int tail, uint32_t from = 0, uint32_t to = 0) {
    std::string data;
    auto u16 = [](std::string &out, uint32_t v) { out += char(v & 255); out += char(v >> 8 & 255); };
    auto u32 = [&](std::string &out, uint32_t v) { u16(out, v & 0xFFFF); u16(out, v >> 16); };
    for (int n = 0; n < lead + sound + tail; n++) {
        u16(data, n >= lead && n < lead + sound ? 1000 + n - lead : 0);
    }
    std::string body = "WAVEfmt ";
    u32(body, 16), u16(body, 1), u16(body, 1), u32(body, kRate), u32(body, kRate * 2), u16(body, 2), u16(body, 16);
    if (to) {
        body += "smpl";
        u32(body, 60);
        for (uint32_t v : {0u, 0u, 125000u, 60u, 0u, 0u, 0u, 1u, 0u, /* the loop */ 0u, 0u, from, to, 0u, 0u}) {
            u32(body, v);
        }
    }
    body += "data";
    u32(body, static_cast<uint32_t>(data.size()));
    body += data;
    std::string file = "RIFF";
    u32(file, static_cast<uint32_t>(body.size()));
    std::ofstream(path, std::ios::binary) << file + body;
}

// The first `count` samples a song plays, from its second frame (the first fades in), as what the WAV holds
std::vector<int> Play(const std::filesystem::path &folder, uint16_t song, size_t count, uint32_t skipTo = 0) {
    neogecomp::Soundtrack tap;
    neogecomp::Soundtrack::Config config;
    config.driver = neogecomp::Soundtrack::Driver::Range;
    config.musicFrom = 0x21;
    config.musicBelow = 0x23;
    tap.FindMusic(std::vector<uint8_t>(16), config);
    port::SoundtrackPlayer player;
    player.Open(folder.string(), tap);
    neogecomp::Soundtrack::State state;
    state.song = song;
    state.serial = 1;
    std::vector<float> out;
    player.Make(state, true, out);
    while (player.Preparing()) { // (it goes on beside the game: here it is waited for, with the game held)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        player.Make(state, true, out);
    }
    if (skipTo) { // (a save state loaded)
        state.frames = skipTo;
        player.Make(state, true, out);
    }
    std::vector<int> heard;
    for (size_t ended = 0; heard.size() < count && ended < 30;) {
        state.frames++;
        player.Make(state, true, out);
        ended = out.empty() ? ended + 1 : 0;
        for (size_t n = 0; n < out.size(); n += 2) {
            heard.push_back(static_cast<int>(std::lround(out[n] * 32768)));
        }
    }
    return heard;
}

// What is heard is the file from its start, then from..to again and again (once: to its end, and nothing after).
// `at`: the sample the first one heard is
void Check(const char *what, const std::vector<int> &heard, int lead, int sound, int total, int from, int to, bool once = false, uint64_t at = 0) {
    const size_t faded = static_cast<size_t>(kRate / neogecomp::NeoGeo::kFramesPerSecond) + 1;
    size_t wrong = 0, first = 0;
    for (size_t n = faded; n < heard.size(); n++) {
        uint64_t place = at + n;
        if (!once && place >= static_cast<uint64_t>(to)) {
            place = from + (place - from) % (to - from);
        }
        const int p = static_cast<int>(place), want = p >= lead && p < lead + sound ? 1000 + p - lead : 0;
        if (heard[n] != want && !wrong++) {
            first = n;
        }
    }
    Expect(!wrong && heard.size() > faded && (!once || heard.size() == static_cast<size_t>(total)), what);
    if (wrong) {
        printf("  %zu of %zu samples wrong, the first %zu (%d)\n", wrong, heard.size(), first, heard[first]);
    }
}

bool Near(const std::vector<float> &a, const float *b) {
    for (size_t n = 0; n < a.size(); n++) {
        if (std::fabs(a[n] - b[n]) > 1e-4f) {
            return false;
        }
    }
    return true;
}

// A file played as song 21 for three repeats, against its samples: read whole first, so that a wrong place shows
void Repeats(const char *path, const port::Decoder &d, const std::vector<float> &all, uint64_t length) {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() /
                                         ("soundtrack-loop-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(folder);
    std::ofstream(folder / "soundtrack.ini") << "[21]\nfile = " << std::filesystem::absolute(path).string() << "\n";
    uint64_t from = d.loopStart >= 0 ? d.loopStart : 0, to = d.loopEnd > d.loopStart ? d.loopEnd : length;
    if (d.loopStart < 0) {
        uint64_t first = length, last = 0;
        for (uint64_t n = 0; n < all.size(); n++) {
            if (std::fabs(all[n]) > 0.001f) {
                first = std::min(first, n / d.channels);
                last = n / d.channels + 1;
            }
        }
        if (last > first && double(first + length - last) >= 0.5 * d.rate) {
            from = first, to = last;
        }
    }
    neogecomp::Soundtrack tap;
    neogecomp::Soundtrack::Config config;
    config.driver = neogecomp::Soundtrack::Driver::Range;
    config.musicFrom = 0x21;
    config.musicBelow = 0x22;
    tap.FindMusic(std::vector<uint8_t>(16), config);
    port::SoundtrackPlayer player;
    player.Open(folder.string(), tap);
    neogecomp::Soundtrack::State state;
    state.song = 0x21;
    state.serial = 1;
    std::vector<float> out;
    uint64_t at = 0, heard = 0, wrong = 0, firstWrong = 0;
    int repeats = 0;
    double slowest = 0;
    while (repeats < 3 && heard < 4 * length) {
        const auto before = std::chrono::steady_clock::now();
        player.Make(state, true, out);
        const std::chrono::duration<double, std::milli> took = std::chrono::steady_clock::now() - before;
        if (state.frames) {
            slowest = std::max(slowest, took.count());
        }
        for (size_t n = 0; n < out.size(); n += 2, heard++) {
            if (state.frames > 1 && std::fabs(out[n] - all[at * d.channels]) > 1e-4f && !wrong++) {
                firstWrong = heard;
            }
            if (++at == to) {
                at = from;
                repeats++;
            }
        }
        state.frames++;
        while (player.Preparing() && state.frames % 60 == 1) { // (a real game's frames take longer: the thread gets its time)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            player.Make(state, true, out);
            for (size_t n = 0; n < out.size(); n += 2, heard++) {
                if (++at == to) {
                    at = from;
                    repeats++;
                }
            }
        }
    }
    Expect(repeats == 3 && !wrong, "  repeats from " + std::to_string(from) + " to " + std::to_string(to) + " to the sample, the slowest frame " +
                                       std::to_string(slowest) + " ms");
    if (wrong) {
        printf("  %llu wrong, the first at %llu\n", static_cast<unsigned long long>(wrong), static_cast<unsigned long long>(firstWrong));
    }
    std::filesystem::remove(folder / "soundtrack.ini");
    std::filesystem::remove(folder);
}

// The songs changed again and again while their files are still being read
void Switching(int files, char **paths) {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() /
                                         ("soundtrack-loop-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(folder);
    {
        std::ofstream ini(folder / "soundtrack.ini");
        for (int n = 0; n < files; n++) {
            char section[8];
            snprintf(section, sizeof(section), "[%02x]", 0x21 + n);
            ini << section << "\nloop = yes\nfile = " << std::filesystem::absolute(paths[n]).string() << "\n";
        }
    }
    neogecomp::Soundtrack tap;
    neogecomp::Soundtrack::Config config;
    config.driver = neogecomp::Soundtrack::Driver::Range;
    config.musicFrom = 0x21;
    config.musicBelow = 0x21 + files;
    tap.FindMusic(std::vector<uint8_t>(16), config);
    size_t made = 0;
    {
        port::SoundtrackPlayer player;
        player.Open(folder.string(), tap);
        neogecomp::Soundtrack::State state;
        std::vector<float> out;
        for (int change = 0; change < 60; change++) {
            state.song = 0x21 + change % files;
            state.serial++;
            state.frames = change % 7 ? 0 : 9000;
            for (int frame = 0; frame < 1 + change % 5; frame++, state.frames++) {
                player.Make(state, true, out);
                made += out.size();
                std::this_thread::sleep_for(std::chrono::milliseconds(change % 4));
            }
        }
    } // (and stopped while one is being read)
    Expect(made > 0, "songs changed while their files are being read");
    std::filesystem::remove(folder / "soundtrack.ini");
    std::filesystem::remove(folder);
}

} // namespace

namespace neogecomp {
const Game &ThisGame() {
    static Game game;
    game.songs.assign(std::begin(kSongs), std::end(kSongs));
    return game;
}
} // namespace neogecomp

int main(int argc, char **argv) {
    for (int n = 1; n < argc; n++) {
        const std::unique_ptr<port::Decoder> d = port::OpenDecoder(argv[n]);
        if (!d) {
            printf("%s: not read\n", argv[n]);
            continue;
        }
        std::vector<float> all, buffer(1024 * d->channels);
        while (const size_t got = d->Read(buffer.data(), 1024)) {
            all.insert(all.end(), buffer.begin(), buffer.begin() + got * d->channels);
        }
        const uint64_t length = all.size() / d->channels;
        printf("%s: %d Hz, %llu samples, loop %lld - %lld\n", argv[n], d->rate, static_cast<unsigned long long>(length),
               static_cast<long long>(d->loopStart), static_cast<long long>(d->loopEnd));
        bool good = length > 2048;
        for (uint64_t part : {5, 2, 7, 0, 3, 9}) { // (forward and back)
            const uint64_t place = good ? (length - 1024) * part / 10 : 0;
            good = good && d->Seek(place) && d->Read(buffer.data(), 1024) == 1024 && Near(buffer, &all[place * d->channels]);
        }
        Expect(good, "  every place gone to is the right one");
        Repeats(argv[n], *d, all, length);
    }
    if (argc > 1) {
        Switching(argc - 1, argv + 1);
    }
    if (argc > 1) {
        return failed != 0;
    }
    const std::filesystem::path folder = std::filesystem::temp_directory_path() /
                                         ("soundtrack-loop-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(folder);
    const std::filesystem::path wav = folder / "21.wav", ini = folder / "soundtrack.ini";
    const size_t count = 60000;

    WriteWav(wav, 0, 16000, 0);
    Check("no silence: repeats whole", Play(folder, 0x21, count), 0, 16000, 16000, 0, 16000);
    WriteWav(wav, 0, 16000, 9000);
    Check("silence at the end: left out", Play(folder, 0x21, count), 0, 16000, 25000, 0, 16000);
    WriteWav(wav, 1500, 16000, 9000);
    Check("silence at both ends: the first is heard once", Play(folder, 0x21, count), 1500, 16000, 26500, 1500, 17500);
    const uint32_t frames = 300;
    Check("a state loaded after a repeat: at the same place", Play(folder, 0x21, count, frames), 1500, 16000, 26500, 1500, 17500, false,
          static_cast<uint64_t>(frames * (kRate / neogecomp::NeoGeo::kFramesPerSecond)));
    WriteWav(wav, 0, 16000, 2000);
    Check("a rest of a quarter second: stays", Play(folder, 0x21, count), 0, 16000, 18000, 0, 18000);
    WriteWav(wav, 0, 0, 16000);
    Check("nothing but silence: repeats whole", Play(folder, 0x21, count), 0, 0, 16000, 0, 16000);
    WriteWav(wav, 0, 16000, 9000, 4000, 11999);
    Check("a WAV's sampler loop", Play(folder, 0x21, count), 0, 16000, 25000, 4000, 12000);
    WriteWav(wav, 0, 16000, 9000);
    std::ofstream(ini) << "[21]\nloop = 1 - 3\n";
    Check("soundtrack.ini's loop, silence and all", Play(folder, 0x21, count), 0, 16000, 25000, 8000, 24000);
    WriteWav(folder / "22.wav", 0, 16000, 9000);
    Check("a song played once: to its end", Play(folder, 0x22, count), 0, 16000, 25000, 0, 25000, true);

    for (const std::filesystem::path &file : {wav, folder / "22.wav", ini, folder}) {
        std::filesystem::remove(file);
    }
    printf(failed ? "%d failed\n" : "all passed\n", failed);
    return failed != 0;
}
