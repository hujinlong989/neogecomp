// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// SHA-1 (RFC 3174), as MAME's lists give it for each ROM: what tells a file from another made to have its CRC-32
// (runtime/romset.cpp).
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace neogecomp {

// The SHA-1 of `size` bytes, as 40 lower-case hex digits
inline std::string Sha1Hex(const uint8_t *data, size_t size) {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    const auto turn = [](uint32_t x, int n) { return x << n | x >> (32 - n); };
    const auto block = [&](const uint8_t *p) {
        uint32_t w[80];
        for (int i = 0; i < 16; i++, p += 4) {
            w[i] = static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3];
        }
        for (int i = 16; i < 80; i++) {
            w[i] = turn(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        const auto step = [&](uint32_t f, uint32_t k, uint32_t word) {
            const uint32_t next = turn(a, 5) + f + e + k + word;
            e = d;
            d = c;
            c = turn(b, 30);
            b = a;
            a = next;
        };
        for (int i = 0; i < 20; i++) {
            step(d ^ (b & (c ^ d)), 0x5A827999, w[i]);
        }
        for (int i = 20; i < 40; i++) {
            step(b ^ c ^ d, 0x6ED9EBA1, w[i]);
        }
        for (int i = 40; i < 60; i++) {
            step((b & c) | (d & (b | c)), 0x8F1BBCDC, w[i]);
        }
        for (int i = 60; i < 80; i++) {
            step(b ^ c ^ d, 0xCA62C1D6, w[i]);
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    };
    size_t at = 0;
    for (; at + 64 <= size; at += 64) {
        block(data + at);
    }
    // (the last bytes, a one bit after them, and the length in bits at the end of a block)
    uint8_t tail[128] = {};
    const size_t left = size - at, length = left < 56 ? 64 : 128;
    if (left) {
        std::memcpy(tail, data + at, left);
    }
    tail[left] = 0x80;
    for (int i = 0; i < 8; i++) {
        tail[length - 1 - static_cast<size_t>(i)] = static_cast<uint8_t>(static_cast<uint64_t>(size) * 8 >> (8 * i));
    }
    block(tail);
    if (length == 128) {
        block(tail + 64);
    }
    std::string hex;
    for (const uint32_t word : h) {
        for (int shift = 28; shift >= 0; shift -= 4) {
            hex += "0123456789abcdef"[word >> shift & 15];
        }
    }
    return hex;
}

} // namespace neogecomp
