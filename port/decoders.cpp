// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp (adapted from cps2recomp).
//
// (the decoders themselves are third_party/'s, public domain or MIT-0, compiled here unchanged)
#include "decoders.h"
#include "content.h"

#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#define STB_VORBIS_NO_PUSHDATA_API
#include "../third_party/stb_vorbis.c"
// (file-local: libchdr, which reads a Neo Geo CD's .chd for port/cd_audio.cpp, carries its own dr_flac)
#define DRFLAC_API static
#define DR_FLAC_IMPLEMENTATION
#include "../third_party/dr_flac.h"
#define DR_MP3_IMPLEMENTATION
#include "../third_party/dr_mp3.h"
#define DR_WAV_IMPLEMENTATION
#include "../third_party/dr_wav.h"
// (stb_vorbis leaves these defined)
#undef L
#undef C
#undef R

namespace port {

namespace {
    std::filesystem::path PathOf(const std::string &path) {
        return std::filesystem::path(std::u8string(path.begin(), path.end()));
    }

    FILE *OpenRead(const std::string &path) {
#ifdef _WIN32
        return _wfopen(PathOf(path).wstring().c_str(), L"rb");
#else
        return fopen(path.c_str(), "rb");
#endif
    }

    // A loop tag ("LOOPSTART=12345"), as RPG Maker and many soundtrack packs write them
    void LoopTag(Decoder &decoder, const char *comment, size_t size) {
        std::string text(comment, size);
        const size_t eq = text.find('=');
        if (eq == std::string::npos) {
            return;
        }
        std::string key = text.substr(0, eq);
        for (char &c : key) {
            c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
        }
        const long long value = atoll(text.c_str() + eq + 1);
        if (key == "LOOPSTART") {
            decoder.loopStart = value;
        } else if (key == "LOOPEND") {
            decoder.loopEnd = value;
        } else if (key == "LOOPLENGTH") {
            decoder.loopEnd = -2 - value; // (made an end once the start is known)
        }
    }
    void LoopLength(Decoder &decoder) {
        if (decoder.loopEnd <= -2) {
            decoder.loopEnd = decoder.loopStart >= 0 ? decoder.loopStart + (-2 - decoder.loopEnd) : -1;
        }
    }

    // An MP3's loop tags: ID3v2's "TXXX" frames ("TXX" in 2.2), each a name and a value of the tagger's own
    void Id3LoopTags(Decoder &decoder, const uint8_t *tag, size_t size) {
        if (size < 10) {
            return;
        }
        const int version = tag[3];
        auto number = [](const uint8_t *at, int bytes, int bits) {
            uint32_t value = 0;
            for (int n = 0; n < bytes; n++) {
                value = value << bits | (at[n] & ((1u << bits) - 1));
            }
            return value;
        };
        // ("unsynchronised" bytes: a 00 put after each FF)
        auto resync = [](const uint8_t *from, const uint8_t *to) {
            std::vector<uint8_t> bytes;
            for (const uint8_t *at = from; at < to; at++) {
                bytes.push_back(*at);
                if (*at == 0xFF && at + 1 < to && at[1] == 0) {
                    at++;
                }
            }
            return bytes;
        };
        const bool unsync = (tag[5] & 0x80) != 0;
        const std::vector<uint8_t> body = unsync && version < 4 ? resync(tag + 10, tag + size) : std::vector<uint8_t>(tag + 10, tag + size);
        size_t at = 0;
        if (version >= 3 && (tag[5] & 0x40) && body.size() >= 4) { // (an extended header; 2.4 counts its size's own bytes)
            at = version == 3 ? size_t{4} + number(body.data(), 4, 8) : number(body.data(), 4, 7);
        }
        const size_t head = version == 2 ? 6 : 10;
        while (at < body.size() && body.size() - at > head && body[at] != 0) {
            const uint8_t *frame = body.data() + at;
            const size_t length = version == 2 ? number(frame + 3, 3, 8) : version == 3 ? number(frame + 4, 4, 8) : number(frame + 4, 4, 7);
            if (length > body.size() - at - head) {
                break;
            }
            at += head + length;
            if (memcmp(frame, version == 2 ? "TXX" : "TXXX", version == 2 ? 3 : 4) != 0) {
                continue;
            }
            std::vector<uint8_t> text(frame + head, frame + head + length);
            if (version == 4 && (frame[9] & 0x01) && text.size() >= 4) {
                text.erase(text.begin(), text.begin() + 4); // (its size once more)
            }
            if (version == 4 && (unsync || (frame[9] & 0x02))) {
                text = resync(text.data(), text.data() + text.size());
            }
            if (text.empty()) {
                continue;
            }
            // The encoding, the name, a zero and the value. In UTF-16 (1, 2) a character is two bytes: the names and
            // numbers looked for are plain letters, so its other byte and the byte order mark are left out
            const size_t wide = text[0] == 1 || text[0] == 2 ? 2 : 1;
            std::string comment;
            bool named = false;
            for (size_t n = 1; n + wide <= text.size(); n += wide) {
                const unsigned value = wide == 2 ? (text[n] ? (text[n + 1] ? 0x100u : text[n]) : text[n + 1]) : text[n];
                if (value == 0) {
                    if (named) {
                        break;
                    }
                    named = true;
                    comment += '=';
                } else if (value < 0x80) {
                    comment += static_cast<char>(value);
                }
            }
            LoopTag(decoder, comment.data(), comment.size());
        }
    }

    struct Vorbis final : Decoder {
        stb_vorbis *v = nullptr;
        ~Vorbis() override {
            stb_vorbis_close(v);
        }
        bool Seek(uint64_t sample) override {
            return stb_vorbis_seek(v, static_cast<unsigned>(sample)) != 0;
        }
        size_t Read(float *out, size_t samples) override {
            return static_cast<size_t>(stb_vorbis_get_samples_float_interleaved(v, channels, out, static_cast<int>(samples * channels)));
        }
    };

    struct Flac final : Decoder {
        drflac *f = nullptr;
        ~Flac() override {
            drflac_close(f);
        }
        bool Seek(uint64_t sample) override {
            return drflac_seek_to_pcm_frame(f, sample);
        }
        size_t Read(float *out, size_t samples) override {
            return static_cast<size_t>(drflac_read_pcm_frames_f32(f, samples, out));
        }
    };

    struct Mp3 final : Decoder {
        drmp3 m{};
        bool open = false;
        ~Mp3() override {
            if (open) {
                drmp3_uninit(&m);
            }
        }
        // (dr_mp3's own way forward leaves out the silence an encoder puts first, and lands that much too early: so the
        // place is counted here, and only its way back to the start is used)
        uint64_t at = 0;
        bool Seek(uint64_t sample) override {
            if (sample < at) {
                if (!drmp3_seek_to_pcm_frame(&m, 0)) {
                    return false;
                }
                at = 0;
            }
            const uint64_t skipped = drmp3_read_pcm_frames_s16(&m, sample - at, nullptr); // (the one that can leave them out)
            at += skipped;
            return at == sample;
        }
        size_t Read(float *out, size_t samples) override {
            const size_t got = static_cast<size_t>(drmp3_read_pcm_frames_f32(&m, samples, out));
            at += got;
            return got;
        }
    };

    struct Wav final : Decoder {
        drwav w{};
        bool open = false;
        ~Wav() override {
            if (open) {
                drwav_uninit(&w);
            }
        }
        bool Seek(uint64_t sample) override {
            return drwav_seek_to_pcm_frame(&w, sample);
        }
        size_t Read(float *out, size_t samples) override {
            return static_cast<size_t>(drwav_read_pcm_frames_f32(&w, samples, out));
        }
    };

    std::unique_ptr<Decoder> OpenVorbis(const std::string &path, std::vector<uint8_t> *bytes) {
        int error = 0;
        auto d = std::make_unique<Vorbis>();
        if (bytes) {
            d->blob = std::move(*bytes);
            d->v = stb_vorbis_open_memory(d->blob.data(), static_cast<int>(d->blob.size()), &error, nullptr);
            if (!d->v) {
                return nullptr;
            }
        } else {
            FILE *file = OpenRead(path);
            if (!file) {
                return nullptr;
            }
            d->v = stb_vorbis_open_file(file, 1, &error, nullptr);
            if (!d->v) {
                fclose(file);
                return nullptr;
            }
        }
        const stb_vorbis_info info = stb_vorbis_get_info(d->v);
        d->rate = static_cast<int>(info.sample_rate);
        d->channels = info.channels;
        d->length = stb_vorbis_stream_length_in_samples(d->v);
        const stb_vorbis_comment comments = stb_vorbis_get_comment(d->v);
        for (int n = 0; n < comments.comment_list_length; n++) {
            LoopTag(*d, comments.comment_list[n], strlen(comments.comment_list[n]));
        }
        LoopLength(*d);
        return d;
    }

    std::unique_ptr<Decoder> OpenFlac(const std::string &path, std::vector<uint8_t> *bytes) {
        auto d = std::make_unique<Flac>();
        auto meta = [](void *self, drflac_metadata *block) {
            if (block->type == DRFLAC_METADATA_BLOCK_TYPE_VORBIS_COMMENT) {
                drflac_vorbis_comment_iterator each;
                drflac_init_vorbis_comment_iterator(&each, block->data.vorbis_comment.commentCount, block->data.vorbis_comment.pComments);
                drflac_uint32 size = 0;
                while (const char *comment = drflac_next_vorbis_comment(&each, &size)) {
                    LoopTag(*static_cast<Decoder *>(self), comment, size);
                }
            }
        };
        if (bytes) {
            d->blob = std::move(*bytes);
            d->f = drflac_open_memory_with_metadata(d->blob.data(), d->blob.size(), meta, d.get(), nullptr);
        } else {
#ifdef _WIN32
            d->f = drflac_open_file_with_metadata_w(PathOf(path).wstring().c_str(), meta, d.get(), nullptr);
#else
            d->f = drflac_open_file_with_metadata(path.c_str(), meta, d.get(), nullptr);
#endif
        }
        if (!d->f) {
            return nullptr;
        }
        d->rate = static_cast<int>(d->f->sampleRate);
        d->channels = d->f->channels;
        d->length = d->f->totalPCMFrameCount;
        LoopLength(*d);
        return d;
    }

    std::unique_ptr<Decoder> OpenMp3(const std::string &path, std::vector<uint8_t> *bytes) {
        auto d = std::make_unique<Mp3>();
        auto meta = [](void *self, const drmp3_metadata *tag) {
            if (tag->type == DRMP3_METADATA_TYPE_ID3V2) {
                Id3LoopTags(*static_cast<Decoder *>(self), static_cast<const uint8_t *>(tag->pRawData), tag->rawDataSize);
            }
        };
        if (bytes) {
            d->blob = std::move(*bytes);
            d->open = drmp3_init_memory_with_metadata(&d->m, d->blob.data(), d->blob.size(), meta, d.get(), nullptr);
        } else {
#ifdef _WIN32
            d->open = drmp3_init_file_with_metadata_w(&d->m, PathOf(path).wstring().c_str(), meta, d.get(), nullptr);
#else
            d->open = drmp3_init_file_with_metadata(&d->m, path.c_str(), meta, d.get(), nullptr);
#endif
        }
        if (!d->open) {
            return nullptr;
        }
        d->rate = static_cast<int>(d->m.sampleRate);
        d->channels = static_cast<int>(d->m.channels);
        d->slowSeek = true;
        LoopLength(*d);
        return d;
    }

    std::unique_ptr<Decoder> OpenWav(const std::string &path, std::vector<uint8_t> *bytes) {
        auto d = std::make_unique<Wav>();
        if (bytes) {
            d->blob = std::move(*bytes);
            d->open = drwav_init_memory_with_metadata(&d->w, d->blob.data(), d->blob.size(), 0, nullptr);
        } else {
#ifdef _WIN32
            d->open = drwav_init_file_with_metadata_w(&d->w, PathOf(path).wstring().c_str(), 0, nullptr);
#else
            d->open = drwav_init_file_with_metadata(&d->w, path.c_str(), 0, nullptr);
#endif
        }
        if (!d->open) {
            return nullptr;
        }
        d->rate = static_cast<int>(d->w.sampleRate);
        d->channels = d->w.channels;
        d->length = d->w.totalPCMFrameCount;
        // (a loop set in a sound editor: the "smpl" chunk's first, whose end is the last sample played)
        for (uint32_t n = 0; n < d->w.metadataCount; n++) {
            const drwav_metadata &tag = d->w.pMetadata[n];
            if (tag.type == drwav_metadata_type_smpl && tag.data.smpl.sampleLoopCount > 0 && d->loopStart < 0) {
                const drwav_smpl_loop &loop = tag.data.smpl.pLoops[0];
                if (loop.type == drwav_smpl_loop_type_forward && loop.lastSampleOffset > loop.firstSampleOffset) {
                    d->loopStart = loop.firstSampleOffset;
                    d->loopEnd = static_cast<int64_t>(loop.lastSampleOffset) + 1;
                }
            }
        }
        return d;
    }
} // namespace

std::unique_ptr<Decoder> OpenDecoder(const std::string &path) {
    unsigned char head[12] = {};
    std::vector<uint8_t> bytes; // (a document of the system's, a file of a folder the player chose on Android: content.h, read whole)
    const bool document = content::IsUri(path);
    if (document) {
        bytes = content::Read(path);
        if (bytes.size() < 4) {
            return nullptr;
        }
        memcpy(head, bytes.data(), std::min(bytes.size(), sizeof(head)));
    } else if (FILE *file = OpenRead(path)) {
        const size_t got = fread(head, 1, sizeof(head), file);
        fclose(file);
        if (got < 4) {
            return nullptr;
        }
    } else {
        return nullptr;
    }
    std::vector<uint8_t> *memory = document ? &bytes : nullptr;
    std::unique_ptr<Decoder> d;
    if (memcmp(head, "OggS", 4) == 0) {
        d = OpenVorbis(path, memory);
    } else if (memcmp(head, "fLaC", 4) == 0) {
        d = OpenFlac(path, memory);
    } else if (memcmp(head, "RIFF", 4) == 0 || memcmp(head, "RF64", 4) == 0) {
        d = OpenWav(path, memory);
    } else {
        d = OpenMp3(path, memory); // (an MP3 starts with a frame or an ID3 tag)
    }
    if (d && (d->rate <= 0 || d->channels <= 0)) {
        d.reset();
    }
    return d;
}

} // namespace port
