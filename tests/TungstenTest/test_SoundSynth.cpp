//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Audio/SoundSynth.hpp"

#include <algorithm>
#include <cmath>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "Tungsten/TungstenException.hpp"

using namespace Tungsten;
using Catch::Matchers::WithinAbs;

namespace
{
    // The number of times the sound goes from negative to non-negative in
    // [first, last).
    size_t count_rises(const Sound& sound, size_t first, size_t last)
    {
        size_t count = 0;
        for (size_t i = first + 1; i < last; ++i)
        {
            if (sound.samples[i - 1] < 0 && sound.samples[i] >= 0)
                ++count;
        }
        return count;
    }

    float peak(const Sound& sound)
    {
        float result = 0;
        for (const auto s : sound.samples)
            result = std::max(result, std::abs(s));
        return result;
    }
}

TEST_CASE("SoundSynth: the length is the envelope's")
{
    const auto sound = synthesize({.attack = 0.1f, .sustain = 0.2f,
                                   .release = 0.3f}, 1000);
    REQUIRE(sound.sample_rate == 1000);
    REQUIRE(sound.samples.size() == 600);
    REQUIRE_THAT(sound.duration(), WithinAbs(0.6f, 1e-6));
}

TEST_CASE("SoundSynth: the envelope rises, holds and fades")
{
    const auto sound = synthesize({.waveform = Waveform::SQUARE,
                                   .start_frequency = 100,
                                   .end_frequency = 100,
                                   .attack = 0.1f, .sustain = 0.1f,
                                   .release = 0.1f, .volume = 0.5f}, 10000);
    REQUIRE(std::abs(sound.samples[1]) < 0.01f);
    REQUIRE_THAT(std::abs(sound.samples[1500]), WithinAbs(0.5f, 1e-6));
    REQUIRE(std::abs(sound.samples.back()) < 0.01f);
    REQUIRE_THAT(peak(sound), WithinAbs(0.5f, 1e-6));
}

TEST_CASE("SoundSynth: the pitch slides from start to end")
{
    const auto sound = synthesize({.waveform = Waveform::SINE,
                                   .start_frequency = 200,
                                   .end_frequency = 800,
                                   .attack = 0, .sustain = 1,
                                   .release = 0}, 48000);
    // About 200 Hz over the first 50 ms, about 800 Hz over the last.
    const auto n = sound.samples.size();
    const auto first = count_rises(sound, 0, 2400);
    const auto last = count_rises(sound, n - 2400, n);
    REQUIRE(first >= 9);
    REQUIRE(first <= 11);
    REQUIRE(last >= 37);
    REQUIRE(last <= 41);
}

TEST_CASE("SoundSynth: noise is the same for the same seed")
{
    const ToneParams params{.waveform = Waveform::NOISE,
                            .start_frequency = 4000,
                            .end_frequency = 4000};
    REQUIRE(synthesize(params, 8000, 7).samples
            == synthesize(params, 8000, 7).samples);
    REQUIRE(synthesize(params, 8000, 7).samples
            != synthesize(params, 8000, 8).samples);
}

TEST_CASE("SoundSynth: mix_into adds at an offset and lengthens")
{
    Sound target{.sample_rate = 10, .samples = {1, 1, 1}};
    const Sound source{.sample_rate = 10, .samples = {1, 2, 3}};
    mix_into(target, source, 0.2f, 0.5f);
    REQUIRE(target.samples == std::vector<float>{1, 1, 1.5f, 1, 1.5f});

    const Sound other{.sample_rate = 20, .samples = {1}};
    REQUIRE_THROWS_AS(mix_into(target, other), TungstenException);
}

TEST_CASE("SoundSynth: a whole number of periods loops seamlessly")
{
    // 11 periods of 110 Hz in 0.1 s: twice that is the same thing twice.
    ToneParams params{.waveform = Waveform::SINE,
                      .start_frequency = 110, .end_frequency = 110,
                      .attack = 0, .sustain = 0.1f, .release = 0};
    const auto once = synthesize(params, 1000);
    params.sustain = 0.2f;
    const auto twice = synthesize(params, 1000);

    REQUIRE(once.samples.size() == 100);
    REQUIRE(twice.samples.size() == 200);
    for (size_t i = 0; i < 100; ++i)
    {
        REQUIRE_THAT(twice.samples[100 + i],
                     WithinAbs(once.samples[i], 1e-3));
    }
}
