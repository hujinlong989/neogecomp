// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp (adapted from cps2recomp).
//
// A custom soundtrack: the game's music played from the player's own files (an arranged soundtrack, say) in place
// of the board's. This is the machine's part of it; port/soundtrack.h plays the files.
//
// On the Neo Geo, the 68000 sends one-byte sound commands to the Z80 through $320000 (NeoSound::Command).
// Most games use SNK's sound driver (Ver 1.x or MAKOTO Ver 3.0), which has a per-command type table in the M1 ROM
// where type 2 is music and 0x20 is the built-in silent "stop BGM" track; other drivers (Psikyo, Nazca, Data East)
// use a command range or a two-byte prefix.
//
// When the game asks for a piece of music the player has a file for, the command is changed to the driver's stop-BGM
// command before the Z80 sees it (and NeoSound maps the Z80's reply back to the original byte so the 68000 sees the
// exact handshake it expected), so the board's music stops while sound effects and voices play as usual. What is
// playing (the song, how long since it started, fades) is counted in the game's frames and kept with save states, so
// save states, run-ahead, rewind and rollback leave it where the game is.
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace neogecomp {

class Archive;

class Soundtrack {
public:
    enum class Driver : uint8_t {
        None = 0,
        SnkTable, // SNK Ver 1.x (tableBase = 0x20) & MAKOTO Ver 3.0 (tableBase = 0x00): type == 2 is BGM, 0x20 stops BGM (Yumekobo's copy, blazstar: 0x5F)
        Range,    // Psikyo (s1945p): [musicFrom, musicBelow) is BGM, stopCmd stops BGM
        Nazca,    // Nazca (turfmast): prefix < 0x20 sets category; prefix == 0x00 + cmd >= 0x20 plays BGM, 0x06 stops BGM
        DataEast, // Data East (wjammers): 2-byte pairs; 0x16/0x17 + song plays BGM, 0x15 stops BGM, 0x16 0x00 stops BGM
        Adk,      // ADK (twinspri): 0xFC makes the next byte a song, 0xFF stops everything, 0xF0/0xF1 fade out, 0xFE undoes 0xFC
        Tracks,   // no sound program's: a conversion of a CD game whose program asks for the disc's tracks (froman2b, by a hook: Track)
    };

    struct Config {
        Driver driver = Driver::None;
        uint32_t table = 0;       // M1 offset of the command-type table (SnkTable), or pointer/table address (Nazca, DataEast), or the 4-byte-per-entry table of the commands after 0xFC (Adk)
        uint32_t tableBase = 0;   // first command in table (0x20 for SNK Ver 1.x, 0x00 for MAKOTO 3.0)
        uint16_t musicFrom = 0;   // Range: first BGM command (inclusive); Tracks: the first track, and below musicBelow
        uint16_t musicBelow = 0;  // Range, Nazca (0: 0x80), SnkTable (0: 0x100): past last BGM command (exclusive)
        uint8_t stopCmd = 0x20;   // command that stops BGM on the board
        uint8_t fadeCmd = 0x0A;   // SnkTable: 2-byte fade-out command (0: none)
        uint32_t paramCmds = 0;   // SnkTable, Range: the commands below 0x20 a byte follows, a bit each (1u << command): that byte asks for no music
        uint8_t afterStopCmd = 0;  // Range: a command sent after stopCmd in the same frame (Pulstar: its reset, 03, is followed by 07; 0: none)
        uint8_t prefixFrom = 0;    // Range: commands from this one up (but 0xFF) are followed by a parameter byte, which is no song (0: none); 02 and FF then reset (Super Dodge Ball)
        uint8_t stopAllCmd = 0;    // Range: a second command that stops BGM, with every other sound (Aero Fighters 2's 0A; 0: none)
        uint8_t fadeOutCmd = 0;    // Range: a command, no byte after it, that fades BGM out over 2 seconds (Aero Fighters 2's 1F; 0: none)
        uint8_t noopCmd = 0;       // Range, SnkTable: a command the driver does nothing for, for --only-song (0: 0xFF, or the table's first of type 0)
        bool noopZero = false;     // Range: 00 is that command (Double Dragon's sound program takes no notice of it)
        uint8_t prefixFadeCmd = 0; // Range: one of the commands with a parameter, that fades BGM out over 2 seconds (Double Dragon's F5; 0: none)
        uint8_t prefixEndCmd = 0;  // Range: another, that ends the sound its parameter names, BGM too (Double Dragon's F0; 0: none)
        uint32_t twoParamCmds = 0; // SnkTable: the same, for those two bytes follow
        // SnkTable: a command whose byte after it plays a sample (Metal Slug 5's 19), the samples from sampleFrom up to
        // sampleBelow being pieces of music: song 0x100 + the byte. Replaced, the board is sent sampleSilent instead, a
        // sample its program plays nothing for; the samples from sampleStop up to sampleFrom are the silences that end it
        uint8_t sampleCmd = 0, sampleFrom = 0, sampleBelow = 0, sampleSilent = 0, sampleStop = 0;
        // SnkTable: a command (one of twoParamCmds) that ends what the command named by its first byte plays: sampleCmd's
        // pieces, where they are the music (Puzzle Bobble 2's 14; 0: none)
        uint8_t endCmd = 0;
        // Range: the commands among its first 32 that are effects, no music, a bit each (1u << (command - musicFrom))
        uint32_t effects = 0;
    };

    // Inspect the cartridge's decrypted M1 ROM and build the list of music song numbers.
    // (Not kept with save states: the port sets them.)
    void FindMusic(const std::vector<uint8_t> &m1, const Config &config);
    bool Configured() const {
        return m_config.driver != Driver::None && !m_songs.empty();
    }
    bool IsMusic(uint16_t song) const {
        return song < m_music.size() && m_music[song];
    }
    const std::vector<uint16_t> &MusicSongs() const {
        return m_songs;
    }

    // The songs the player's files are for (the port sets it; empty: the board plays all its music)
    void Replace(std::vector<bool> songs) {
        m_replaced = std::move(songs);
    }
    bool Replaced(uint16_t song) const {
        return (song < m_replaced.size() && m_replaced[song]) || Quiet(song);
    }
    // Another game's stage is shown with its own music (runtime/guest.h): the game's stage tunes are not to be heard, from
    // the board or a file. While one of them is what the game plays (state.song), the other game's music is
    std::vector<uint16_t> stageTunes;
    bool quiet = false;
    bool Quiet(int song) const {
        return quiet && song >= 0 && std::find(stageTunes.begin(), stageTunes.end(), song) != stageTunes.end();
    }
    // The other game's music is over while the tune goes on (its stage turned off in the fight): the tune asked for again,
    // for the board to play, where a song is one byte to the driver (the rest: from the next piece of music on). One the
    // player has a file for plays from that
    void Loud() {
        const bool was = Quiet(state.song);
        quiet = false;
        if (!was || Replaced(static_cast<uint16_t>(state.song))) {
            return;
        }
        if (state.song < 0x100 && (m_config.driver == Driver::SnkTable || m_config.driver == Driver::Range)) {
            state.owed = static_cast<uint8_t>(state.song);
        }
        state.song = -1;
    }
    bool AnyReplaced() const {
        for (bool b : m_replaced) {
            if (b) {
                return true;
            }
        }
        return false;
    }

    static constexpr uint32_t kFull = 0x10000;
    struct State {
        int32_t song = -1;         // the song a file is playing for (-1: none; the board's music, if any, is heard)
        uint32_t serial = 0;       // counts the starts: the same song asked for again starts again
        uint32_t frames = 0;       // frames since it started
        uint32_t level = kFull;    // its volume, with the game's music fades (kFull: as loud as it goes)
        int32_t step = 0;          // ... and how much that changes in a frame (0: it stays)
        uint32_t target = kFull;
        uint32_t allLevel = kFull; // everything's fade
        int32_t allStep = 0;
        // Multi-byte command tracking (kept in save states so rollback/load-state stays aligned)
        uint8_t pending = 0;       // SnkTable: parameter bytes to skip; DataEast: 1 when expecting 2nd byte
        uint8_t prefix = 0;        // Nazca: last < 0x20 category; DataEast: 1st byte of pair; SnkTable: command taking param
        uint8_t owed = 0;          // Adk: a command of the port's own for the Z80, sent as the frame ends (0: none)
        uint8_t pad[1] = {};
    };
    State state;

    // The 68000 wrote `code` to $320000: returns the byte the Z80 should receive instead.
    // (NEOGECOMP_SOUNDTRACK_LOG: each piece of music asked for, and each stop/fade, to stderr with the frame)
    uint8_t Request(uint8_t code, uint64_t frame);
    // The game asked for a CD's track (Driver::Tracks), or for the music to stop (one that is no music: 0)
    void Track(uint8_t track, uint64_t frame) {
        m_track = true;
        Request(track, frame);
        m_track = false;
    }
    // A frame has passed
    void Frame();
    // A command the Z80 is to have besides the 68000's, once (0: none): ADK's driver needs two to stop its music where a
    // file plays for the next song. Only ever with a song replaced
    uint8_t TakeOwed() {
        const uint8_t code = state.owed;
        state.owed = 0;
        return code;
    }
    void Reset() {
        state = State{};
    }
    void Serialize(Archive &ar);

    // (tools: the first piece of music asked for played as this one instead, and every command after it sent as one the
    // driver does nothing for, so that the song is heard alone; -1: none. Not kept with save states)
    int onlySong = -1;
    uint8_t Nothing() const { return m_nothing; }

private:
    Config m_config;
    std::vector<bool> m_music, m_replaced;
    std::vector<uint16_t> m_songs;
    bool m_onlyStarted = false;
    uint64_t m_onlyFrame = 0;
    bool m_track = false; // (within Track: the code is a track, not a command for the Z80)
    uint8_t m_nothing = 0xFF; // (the command --only-song sends after the song: one the driver does nothing for)
    uint64_t m_lastStart = 0; // (the frame a replaced song was last asked for: Request)
};

} // namespace neogecomp
