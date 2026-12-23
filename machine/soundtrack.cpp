// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp (adapted from cps2recomp).
#include "soundtrack.h"

#include "../runtime/state.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace neogecomp {

void Soundtrack::FindMusic(const std::vector<uint8_t> &m1, const Config &config) {
    m_config = config;
    m_music.assign(0x200, false);
    m_nothing = 0xFF;
    m_songs.clear();
    if (m1.empty() || config.driver == Driver::None) {
        return;
    }
    switch (config.driver) {
    case Driver::SnkTable:
        if (config.noopCmd) {
            m_nothing = config.noopCmd;
        }
        for (uint32_t cmd = 0x20; cmd < (config.musicBelow ? config.musicBelow : 0x100u); cmd++) {
            if (cmd < config.tableBase || cmd == config.stopCmd) {
                continue;
            }
            const uint32_t at = config.table + (cmd - config.tableBase);
            if (at < m1.size() && m1[at] == 2) {
                m_music[cmd] = true;
                m_songs.push_back(static_cast<uint16_t>(cmd));
            }
            // (a command the table gives nothing to do, for --only-song: FF is a sound in The Last Blade, 00 plays
            // the song again in KOF 2003)
            if (at < m1.size() && m1[at] == 0 && m_nothing == 0xFF) {
                m_nothing = static_cast<uint8_t>(cmd);
            }
        }
        for (uint32_t sample = config.sampleFrom; config.sampleCmd && sample < config.sampleBelow; sample++) {
            m_music[0x100 + sample] = true;
            m_songs.push_back(static_cast<uint16_t>(0x100 + sample));
        }
        break;
    case Driver::Tracks:
    case Driver::Range:
        if (config.noopCmd || config.noopZero) {
            m_nothing = config.noopCmd;
        }
        for (uint32_t cmd = config.musicFrom; cmd < config.musicBelow && cmd < 0x100; cmd++) {
            if (cmd - config.musicFrom < 32 && (config.effects >> (cmd - config.musicFrom) & 1) != 0) {
                continue;
            }
            m_music[cmd] = true;
            m_songs.push_back(static_cast<uint16_t>(cmd));
        }
        break;
    case Driver::Nazca: {
        // config.table holds the pointer address in M1 (e.g. 0x0084) to the 4-byte-per-entry BGM table
        if (config.table + 2 > m1.size()) {
            break;
        }
        const uint32_t base = static_cast<uint32_t>(m1[config.table]) | (static_cast<uint32_t>(m1[config.table + 1]) << 8);
        const uint32_t below = config.musicBelow ? config.musicBelow : 0x80;
        for (uint32_t cmd = 0x20; cmd < below; cmd++) {
            const uint32_t at = base + (cmd - 0x20) * 4;
            if (at + 3 > m1.size()) {
                break;
            }
            if ((m1[at] | m1[at + 1] | m1[at + 2]) != 0) {
                m_music[cmd] = true;
                m_songs.push_back(static_cast<uint16_t>(cmd));
            }
        }
        break;
    }
    case Driver::DataEast:
        // config.table is the 3-byte-per-entry BGM table in M1 (e.g. 0x7100); 00 00 00 is silence
        for (uint32_t song = 1; song < 0x40; song++) {
            const uint32_t at = config.table + song * 3;
            if (at + 3 > m1.size()) {
                break;
            }
            if ((m1[at] | m1[at + 1] | m1[at + 2]) != 0) {
                m_music[song] = true;
                m_songs.push_back(static_cast<uint16_t>(song));
            }
        }
        break;
    case Driver::Adk:
        // config.table is the table of the commands after 0xFC, 4 bytes each: 0x40 first is music (below 4: the board's own)
        m_nothing = 0xFE; // (undoes a 0xFC, and there is none: 0xFF would stop the song)
        for (uint32_t cmd = 0x04; cmd < 0xF0; cmd++) {
            const uint32_t at = config.table + cmd * 4;
            if (at + 4 > m1.size()) {
                break;
            }
            if (m1[at] == 0x40) {
                m_music[cmd] = true;
                m_songs.push_back(static_cast<uint16_t>(cmd));
            }
        }
        break;
    case Driver::None:
        break;
    }
}

uint8_t Soundtrack::Request(uint8_t code, uint64_t frame) {
    if (m_config.driver == Driver::None) {
        return code;
    }
    static const bool log = getenv("NEOGECOMP_SOUNDTRACK_LOG") != nullptr;
    if (onlySong >= 0 && m_onlyStarted) {
        // (--only-song: nothing after the song, so it is heard alone; but a program that resets the sound program straight
        // after its first song asks for that song again: Legend of Success Joe)
        if (!(m_config.driver == Driver::SnkTable && code == 0x03 && frame - m_onlyFrame < 60)) {
            return m_nothing;
        }
        m_onlyStarted = false;
    }

    auto startSong = [&](uint16_t song, uint8_t replacement) -> uint8_t {
        if (!IsMusic(song)) {
            return code;
        }
        if (onlySong >= 0) {
            song = static_cast<uint16_t>(onlySong);
            code = static_cast<uint8_t>(onlySong);
            m_onlyStarted = true;
            m_onlyFrame = frame;
        }
        // (Samurai Shodown V Special asks for its win song on every frame for 3 seconds: a song already playing that is
        // asked for again on the next frame or two plays on, where starting it again would hold its file at its start)
        if (Replaced(song) && state.song == song && frame >= m_lastStart && frame - m_lastStart <= 2) {
            m_lastStart = frame;
            return replacement;
        }
        if (log) {
            fprintf(stderr, "soundtrack: frame %llu %s %02X\n", static_cast<unsigned long long>(frame),
                    Replaced(song) ? "music (file)" : "music", song);
        }
        if (!Replaced(song)) {
            // (the board's own; but a sampled piece plays on beside a song, as Metal Slug 5's Mission 1 does)
            if (!(song < 0x100 && state.song >= 0x100)) {
                state.song = -1;
            }
            return code;
        }
        m_lastStart = frame;
        state.song = song;
        state.serial++;
        state.frames = 0;
        state.level = state.target = kFull;
        state.step = 0;
        state.allLevel = kFull;
        state.allStep = 0;
        return replacement;
    };

    auto stopMusic = [&]() {
        if (log && state.song >= 0) {
            fprintf(stderr, "soundtrack: frame %llu stop (%02X)\n", static_cast<unsigned long long>(frame), code);
        }
        state.song = -1;
        state.level = state.target = kFull;
        state.step = 0;
        state.allLevel = kFull;
        state.allStep = 0;
    };

    switch (m_config.driver) {
    case Driver::SnkTable:
        if (code == 0x01 || code == 0x03) {
            // (reset / slot switch: cancels any pending parameter byte too)
            state.pending = 0;
            state.prefix = 0;
            stopMusic();
            return code;
        }
        if (state.pending > 0 && state.prefix == m_config.sampleCmd && m_config.sampleCmd != 0) {
            state.pending = 0;
            state.prefix = 0;
            if (code >= m_config.sampleFrom && code < m_config.sampleBelow) {
                return startSong(static_cast<uint16_t>(0x100 + code), m_config.sampleSilent);
            }
            if (code >= m_config.sampleStop && code < m_config.sampleFrom && state.song >= 0x100) {
                stopMusic();
            }
            return code;
        }
        if (state.pending == 2 && state.prefix == m_config.endCmd && m_config.endCmd != 0 && code == m_config.sampleCmd) {
            stopMusic();
        }
        if (state.pending > 0) {
            state.pending--;
            if (state.prefix == m_config.fadeCmd && m_config.fadeCmd != 0 && state.song >= 0) {
                // Fade out over ~1.5-3 seconds depending on parameter
                const int frames = std::clamp(static_cast<int>(code) * 4, 45, 240);
                state.target = 0;
                state.step = -static_cast<int32_t>(std::max<uint32_t>(1, kFull / static_cast<uint32_t>(frames)));
                if (log) {
                    fprintf(stderr, "soundtrack: frame %llu fade %02X (%d frames)\n", static_cast<unsigned long long>(frame), code, frames);
                }
            }
            if (state.pending == 0) {
                state.prefix = 0;
            }
            return code;
        }
        if (code == 0x00) {
            return code;
        }
        // (06, which the games send as a round begins, leaves the music playing)
        if (code == 0x04 || code == 0x05 || code == m_config.stopCmd) {
            // (the stop command ends the songs, not a sampled piece: Metal Slug 5 sends it just after starting one)
            if (!(code == m_config.stopCmd && state.song >= 0x100)) {
                stopMusic();
            }
            return code;
        }
        if (code < 0x20 && (m_config.twoParamCmds >> code & 1u)) {
            state.pending = 2;
            state.prefix = code;
            return code;
        }
        // SNK Ver 1.x / MAKOTO 3.0 control commands that consume a following parameter byte
        if (code == m_config.fadeCmd && m_config.fadeCmd != 0) {
            state.pending = 1;
            state.prefix = code;
            return code;
        }
        if (code == m_config.sampleCmd && m_config.sampleCmd != 0) {
            state.pending = 1;
            state.prefix = code;
            return code;
        }
        if (m_config.tableBase == 0x20 && (code == 0x14 || code == 0x15 || code == 0x19)) {
            state.pending = 1;
            state.prefix = code;
            return code;
        }
        if (code < 0x20 && (m_config.paramCmds >> code & 1u)) {
            state.pending = 1;
            state.prefix = code;
            return code;
        }
        return startSong(code, m_config.stopCmd);

    case Driver::Range:
        if (state.pending > 0) {
            state.pending--; // (a prefix's parameter: not a song)
            if (state.song >= 0 && m_config.prefixFadeCmd && state.prefix == m_config.prefixFadeCmd) {
                state.target = 0;
                state.step = -static_cast<int32_t>(kFull / 120);
            } else if (state.song == code && m_config.prefixEndCmd && state.prefix == m_config.prefixEndCmd) {
                stopMusic();
            }
            state.prefix = 0;
            return code;
        }
        if (m_config.prefixFrom && code != 0xFF && code >= m_config.prefixFrom) {
            state.pending = 1;
            state.prefix = code;
            return code;
        }
        if (code < 0x20 && (m_config.paramCmds >> code & 1u)) {
            state.pending = 1;
            state.prefix = code;
            return code;
        }
        if (m_config.prefixFrom && (code == 0x02 || code == 0xFF)) {
            stopMusic();
            return code;
        }
        if (code == 0x01 || code == 0x03 || ((code == 0x04 || code == 0x05) && !m_music[code]) || code == m_config.stopCmd ||
            (m_config.stopAllCmd && code == m_config.stopAllCmd)) {
            stopMusic();
            return code;
        }
        if (m_config.fadeOutCmd && code == m_config.fadeOutCmd) {
            if (state.song >= 0) {
                state.target = 0;
                state.step = -static_cast<int32_t>(kFull / 120);
            }
            return code;
        }
        {
            const uint8_t sent = startSong(code, m_config.stopCmd);
            if (sent != code && m_config.afterStopCmd) {
                state.owed = m_config.afterStopCmd;
            }
            return sent;
        }

    case Driver::Tracks:
        if (!m_track) {
            return code; // (a sound of the board's)
        }
        if (!IsMusic(code)) {
            stopMusic();
            return code;
        }
        return startSong(code, code);

    case Driver::Nazca:
        if (code < 0x20) {
            if (code != 0x0F) {
                state.prefix = code;
            }
            if (code == 0x01 || code == 0x03 || code == 0x04 || code == m_config.stopCmd) {
                stopMusic();
            }
            return code;
        }
        if (state.prefix == 0x00) {
            return startSong(code, m_config.stopCmd);
        }
        return code;

    case Driver::DataEast:
        if (state.pending == 0) {
            if (code == 0x01 || code == 0x03 || code == m_config.stopCmd) {
                stopMusic();
                return code;
            }
            if (code == 0x00 || code == 0x1C) {
                return code;
            }
            state.pending = 1;
            state.prefix = code;
            return code;
        }
        state.pending = 0;
        if (state.prefix == 0x16 || state.prefix == 0x17) {
            state.prefix = 0;
            if (code == 0x00) {
                stopMusic();
                return code;
            }
            // Entry 0x00 in Data East's BGM table is 00 00 00 (calls stop-BGM and returns silent)
            return startSong(code, 0x00);
        }
        state.prefix = 0;
        return code;

    case Driver::Adk:
        if (code == 0x01 || code == 0x03) {
            state.pending = state.prefix = 0;
            stopMusic();
            return code;
        }
        if (state.pending > 0) {
            state.pending--; // (0xF6's four, 0xFB's one: volumes, no commands)
            return code;
        }
        switch (code) {
        case 0xF0: case 0xF1:
            // (to nothing in 64 steps, each 4 of the driver's ticks for 0xF0 and one for 0xF1: a tick taken as a frame)
            if (state.song >= 0) {
                state.target = 0;
                state.step = -static_cast<int32_t>(kFull / (code == 0xF0 ? 256 : 64));
            }
            return code;
        case 0xF6: state.pending = 4; return code;
        case 0xFB: state.pending = 1; return code;
        case 0xFC: state.prefix = code; return code;
        case 0xFE: state.prefix = 0; return code;
        case 0xFF: stopMusic(); return code;
        default: break;
        }
        if (state.prefix == 0xFC && code < 0xF0) {
            state.prefix = 0;
            const uint8_t sent = startSong(code, 0xFE);
            if (state.song >= 0 && Replaced(code)) {
                // (0xFE in the song's place undoes the 0xFC before it; the board's own music is then stopped)
                state.owed = 0xFF;
            }
            return sent;
        }
        return code;

    case Driver::None:
        return code;
    }
    return code;
}

void Soundtrack::Frame() {
    if (state.song >= 0) {
        state.frames++;
    }
    if (state.step) {
        const int64_t level = static_cast<int64_t>(state.level) + state.step;
        if ((state.step < 0 && level <= state.target) || (state.step > 0 && level >= state.target)) {
            state.level = state.target;
            state.step = 0;
            if (state.level == 0) {
                state.song = -1;
            }
        } else {
            state.level = static_cast<uint32_t>(level);
        }
    }
    if (state.allStep) {
        const int64_t level = static_cast<int64_t>(state.allLevel) + state.allStep;
        state.allLevel = static_cast<uint32_t>(std::clamp<int64_t>(level, 0, kFull));
        if (state.allLevel == kFull) {
            state.allStep = 0;
        }
    }
}

void Soundtrack::Serialize(Archive &ar) {
    ar.Mark(0x534F4E47);
    ar.Pod(state);
}

} // namespace neogecomp
