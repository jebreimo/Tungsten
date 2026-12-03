//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Audio/Music.hpp"

#include <cmath>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace Tungsten;
using Catch::Matchers::WithinAbs;

namespace
{
    // Square waves at full volume with no envelope, so every sample of a
    // note is +-volume.
    const Instrument FLAT{
        .waveform = Waveform::SQUARE,
        .attack = 0,
        .release = 0,
        .volume = 0.5f
    };
}

TEST_CASE("Music: MIDI pitches are in equal temperament")
{
    REQUIRE_THAT(midi_to_frequency(69), WithinAbs(440, 1e-3));
    REQUIRE_THAT(midi_to_frequency(81), WithinAbs(880, 1e-3));
    REQUIRE_THAT(midi_to_frequency(60), WithinAbs(261.626f, 1e-2));
}

TEST_CASE("Music: notes are placed by beat")
{
    // 60 bpm: a beat is a second, 100 samples.
    const Note notes[] = {{.start = 1, .length = 1, .pitch = 69}};
    const auto sound = render_notes(notes, FLAT, 60, 4, 100);

    REQUIRE(sound.samples.size() == 400);
    REQUIRE(sound.samples[99] == 0);
    REQUIRE(std::abs(sound.samples[100]) == 0.5f);
    REQUIRE(std::abs(sound.samples[199]) == 0.5f);
    REQUIRE(sound.samples[200] == 0);
}

TEST_CASE("Music: what passes the end wraps around to the start")
{
    const Note notes[] = {{.start = 3.5f, .length = 1, .pitch = 69,
                           .volume = 0.5f}};
    const auto sound = render_notes(notes, FLAT, 60, 4, 100);

    REQUIRE(std::abs(sound.samples[399]) == 0.25f);
    REQUIRE(std::abs(sound.samples[0]) == 0.25f);
    REQUIRE(std::abs(sound.samples[49]) == 0.25f);
    REQUIRE(sound.samples[50] == 0);
}

TEST_CASE("Music: a pitch slide changes the frequency over the note")
{
    auto instrument = FLAT;
    instrument.waveform = Waveform::SINE;
    instrument.pitch_slide = -12;
    const Note notes[] = {{.length = 4, .pitch = 69}};
    const auto sound = render_notes(notes, instrument, 60, 4, 8000);

    // Rising zero crossings in the first and last tenth of a second.
    auto rises = [&](size_t first, size_t last)
    {
        size_t count = 0;
        for (size_t i = first + 1; i < last; ++i)
        {
            if (sound.samples[i - 1] < 0 && sound.samples[i] >= 0)
                ++count;
        }
        return count;
    };
    const auto n = sound.samples.size();
    REQUIRE(rises(0, 800) >= 40);
    REQUIRE(rises(n - 800, n) <= 25);
}
