// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Karnov's Revenge: its facts for the model viewer (runtime/model.h). Read from the game's own program.
//
// Each character has 96 animations: 48 it stands, walks, is hit and wins with (stepped by 00B202) and 48 moves (begun at
// 0194C0, stepped by 019628). A table has the place of each, 0 for none. An animation is 4 bytes a picture: its number, its
// time and its marks (bit 0: the last).
#include "model_facts.h"

#include "../../../runtime/fight.h"

#include <algorithm>

namespace neogecomp::karnovr {

namespace {
    using fight::Byte;
    using fight::SetByte;
    using fight::SetWord;
    using fight::Word;

    constexpr int kAnimations = 96, kPicturesMost = 64, kMiddle = 640, kBelow = -0x100;
    constexpr uint32_t kTable = 0x05A000;
    // The fighters' blocks. In one: its character, which way it faces (bit 0: left), its picture, whether it has chosen (02),
    // its place and its height
    constexpr uint32_t kPlayer1 = 0x103670, kPlayer2 = 0x103870;
    constexpr uint32_t kCharacter = 0x01, kFlip = 0x21, kPicture = 0x22, kWho = 0xB8, kX = 0xC0, kHeight = 0xC4;
    // (held as a hit holds both: how much longer, and by what, 3 with no shaking, 009DAC; and a mark that the other one goes
    // on, 00B192)
    constexpr uint32_t kHeld = 0x14C, kHeldBy = 0x145, kHeldMarks = 0x146;
    constexpr uint8_t kOtherGoesOn = 0x04;
    constexpr uint32_t kCameraX = 0x103424, kCameraY = 0x103428;
    // How far down the fighters and the floor are drawn as the picture goes up after a jump, and shaken (00CCCA)
    constexpr uint32_t kDown = 0x106928;
    // What the game is at (1: the select screen), and what the round is at (0: its fight, 009430)
    constexpr uint32_t kPhase = 0x106908, kRound = 0x103A72;
    // The last match's stage: for two players the next match is on the one after it (0095E2)
    constexpr uint32_t kLastStage = 0x106932;

    uint32_t RomWord(const Board &b, uint32_t at) {
        return at + 1 < b.program.size() ? static_cast<uint32_t>(b.program[at]) << 8 | b.program[at + 1] : 0;
    }
    uint32_t PlaceOf(const Board &b, int character, int n) {
        return RomWord(b, kTable + 2 * static_cast<uint32_t>(character * kAnimations + n));
    }

    // (a frame for the viewer: its place in the program)
    uint32_t AnimationAt(const Board &b, int character, int, int index) {
        const uint32_t place = PlaceOf(b, character, index);
        if (!place) {
            return 0;
        }
        // (a move with nothing of its own has another's)
        for (int n = 0; n < index; n++) {
            if (PlaceOf(b, character, n) == place) {
                return 0;
            }
        }
        const uint32_t at = kTable + place;
        for (uint32_t n = 0; n < kPicturesMost; n++) {
            if (RomWord(b, at + 4 * n + 2) & 1) {
                return at;
            }
        }
        return 0;
    }
    int FrameTime(const Board &b, int, uint32_t frame) {
        return std::max(static_cast<int>(RomWord(b, frame + 2) >> 8), 1);
    }
    uint32_t NextFrame(const Board &b, int, uint32_t frame) {
        return RomWord(b, frame + 2) & 1 ? 0 : frame + 4;
    }

    void ShowFrame(Board &b, int, uint32_t frame) {
        SetByte(b, kPlayer1 + kHeldBy, 3);
        SetByte(b, kPlayer1 + kHeld, frame ? 3 : 0);
        if (frame) {
            SetWord(b, kPlayer1 + kPicture, static_cast<uint16_t>(RomWord(b, frame)));
            SetWord(b, kPlayer1 + kHeight, 0);
        }
    }

    // The second fighter held below the screen (above it, the picture would go up after it: 00CC58), under the first, which
    // goes on (held, neither pushes the other: 00C786). Its shadow is shown on the floor in turns with the first's (009C06):
    // of the same picture, the same
    void Keep(Board &b, bool) {
        SetByte(b, kPlayer2 + kHeldBy, 3);
        SetByte(b, kPlayer2 + kHeld, 3);
        // (not while an animation is shown)
        const int marks = Byte(b, kPlayer2 + kHeldMarks) & ~kOtherGoesOn;
        SetByte(b, kPlayer2 + kHeldMarks, static_cast<uint8_t>(marks | (Byte(b, kPlayer1 + kHeld) ? 0 : kOtherGoesOn)));
        SetWord(b, kPlayer2 + kPicture, static_cast<uint16_t>(Word(b, kPlayer1 + kPicture)));
        SetWord(b, kPlayer2 + kX, static_cast<uint16_t>(Word(b, kPlayer1 + kX)));
        SetWord(b, kPlayer2 + kHeight, static_cast<uint16_t>(kBelow));
    }
} // namespace

const model::Description &Model() {
    static const model::Description d = [] {
        model::Description m;
        m.characters = {"Ray", "Feilin", "Ryoko", "Matlok", "Samchay", "Lee", "Mizoguchi", "Jean", "Marstorius", "Yungmie", "Zazie", "Clown", "Karnov", "Ox"};
        m.stages = {"City by the bay", "Palace of dancers", "Festival shrine", "Caged music stage", "Temple in the sun", "Stone horse",
                    "Street in Osaka", "Cafe", "Arena in the ruins", "Waterfall", "Savanna at sunset"};
        m.choose = [](Board &b, int character, int stage) {
            if (Word(b, kPhase) == 1 && (Byte(b, kPlayer1 + kWho) & 2) && (Byte(b, kPlayer2 + kWho) & 2)) {
                SetByte(b, kPlayer1 + kCharacter, static_cast<uint8_t>(character));
                SetWord(b, kLastStage, static_cast<uint16_t>(stage - 1));
            }
        };
        m.ready = [](const Board &b) { return Word(b, kPhase) == 2 && !Byte(b, kRound); };
        m.begin = [](Board &b) {
            SetWord(b, kPlayer1 + kX, kMiddle);
            SetByte(b, kPlayer1 + kFlip, Byte(b, kPlayer1 + kFlip) & ~1);
            SetWord(b, kCameraX, kMiddle - NeoVideo::kWidth / 2);
        };
        m.keep = Keep;
        m.lists = 1;
        m.perList = kAnimations;
        m.animationAt = AnimationAt;
        m.frameTime = FrameTime;
        m.nextFrame = NextFrame;
        m.showFrame = ShowFrame;
        // (0: the shadows; 0E: the clock and the bars; from E0 on the stages; the others are the fighters')
        m.kind = [](uint8_t palette) {
            return palette == 0 || palette >= 0xE0 ? NeoVideo::Parts::Stage : palette == 0x0E ? NeoVideo::Parts::Neither : NeoVideo::Parts::Model;
        };
        m.anchor = [](const Board &b, int &x, int &y) {
            x = Word(b, kPlayer1 + kX) - Word(b, kCameraX);
            y = 206 - Word(b, kPlayer1 + kHeight) + Word(b, kCameraY) + Word(b, kDown);
        };
        return m;
    }();
    return d;
}

} // namespace neogecomp::karnovr
