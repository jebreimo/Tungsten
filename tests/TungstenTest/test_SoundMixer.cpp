//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Audio/SoundMixer.hpp"

#include <cmath>
#include <tuple>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "Tungsten/TungstenException.hpp"

using namespace Tungsten;
using Catch::Matchers::WithinAbs;

namespace
{
    constexpr uint32_t RATE = 100;

    // A sound of @a length samples, all with the value @a value.
    Sound constant(size_t length, float value)
    {
        return {.sample_rate = RATE,
                .samples = std::vector<float>(length, value)};
    }

    std::vector<float> mix(SoundMixer& mixer, size_t frames)
    {
        std::vector<float> stereo(2 * frames);
        mixer.mix(stereo);
        return stereo;
    }
}

TEST_CASE("SoundMixer: a sound plays to its end and stops")
{
    SoundMixer mixer(RATE);
    const auto id = mixer.add_sound(constant(3, 0.5f));
    mixer.play(id);
    REQUIRE(mixer.active_voices() == 1);

    const auto out = mix(mixer, 4);
    // Centred: equal power in both channels.
    const auto centre = 0.5f * std::sqrt(0.5f);
    REQUIRE_THAT(out[0], WithinAbs(centre, 1e-6));
    REQUIRE_THAT(out[1], WithinAbs(centre, 1e-6));
    REQUIRE_THAT(out[4], WithinAbs(centre, 1e-6));
    REQUIRE(out[6] == 0);
    REQUIRE(mixer.active_voices() == 0);
}

TEST_CASE("SoundMixer: volume and pan scale the channels")
{
    SoundMixer mixer(RATE);
    const auto id = mixer.add_sound(constant(10, 1));
    mixer.play(id, 0.5f, -1);
    mixer.play(id, 0.25f, 1);

    const auto out = mix(mixer, 1);
    REQUIRE_THAT(out[0], WithinAbs(0.5f, 1e-6));
    REQUIRE_THAT(out[1], WithinAbs(0.25f, 1e-6));

    mixer.set_master_volume(0);
    const auto muted = mix(mixer, 1);
    REQUIRE(muted[0] == 0);
    REQUIRE(muted[1] == 0);
}

TEST_CASE("SoundMixer: sounds are summed and clamped")
{
    SoundMixer mixer(RATE);
    const auto id = mixer.add_sound(constant(10, 0.9f));
    for (int i = 0; i < 3; ++i)
        mixer.play(id, 1, -1);
    const auto out = mix(mixer, 1);
    REQUIRE(out[0] == 1);
    REQUIRE(out[1] == 0);
}

TEST_CASE("SoundMixer: max_instances restarts the oldest copy")
{
    SoundMixer mixer(RATE);
    const auto id = mixer.add_sound(constant(10, 0.1f),
                                    {.max_instances = 2});
    mixer.play(id);
    std::ignore = mix(mixer, 5);
    mixer.play(id);
    mixer.play(id);
    REQUIRE(mixer.active_voices() == 2);

    // Both copies started after the first five frames, so both last
    // another ten.
    std::ignore = mix(mixer, 9);
    REQUIRE(mixer.active_voices() == 2);
    std::ignore = mix(mixer, 1);
    REQUIRE(mixer.active_voices() == 0);
}

TEST_CASE("SoundMixer: the voice limit restarts the oldest voice")
{
    SoundMixer mixer(RATE, 2);
    const auto a = mixer.add_sound(constant(10, 0.1f));
    const auto b = mixer.add_sound(constant(10, 0.2f));
    mixer.play(a, 1, -1);
    std::ignore = mix(mixer, 1);
    mixer.play(b, 1, -1);
    mixer.play(b, 1, -1);
    REQUIRE(mixer.active_voices() == 2);
    // Only the two copies of b are left.
    REQUIRE_THAT(mix(mixer, 1)[0], WithinAbs(0.4f, 1e-6));
}

TEST_CASE("SoundMixer: min_interval ignores plays that come too soon")
{
    SoundMixer mixer(RATE);
    const auto id = mixer.add_sound(constant(100, 0.1f),
                                    {.min_interval = 0.1f});
    mixer.play(id);
    mixer.play(id);
    REQUIRE(mixer.active_voices() == 1);

    std::ignore = mix(mixer, 5);
    mixer.play(id);
    REQUIRE(mixer.active_voices() == 1);

    std::ignore = mix(mixer, 5);
    mixer.play(id);
    REQUIRE(mixer.active_voices() == 2);
}

TEST_CASE("SoundMixer: bad sounds and ids are rejected")
{
    SoundMixer mixer(RATE);
    REQUIRE_THROWS_AS(mixer.add_sound({.sample_rate = 44100}),
                      TungstenException);
    REQUIRE_THROWS_AS(mixer.play(0), TungstenException);
}

TEST_CASE("SoundMixer: a loop repeats until it is stopped")
{
    // At this rate the fades take a single frame.
    SoundMixer mixer(RATE);
    const auto id = mixer.add_sound({.sample_rate = RATE,
                                     .samples = {0.1f, 0.2f, 0.3f}});
    const auto voice = mixer.play_loop(id, 1, -1);
    REQUIRE(voice != 0);

    const auto out = mix(mixer, 7);
    const float expected[] = {0.1f, 0.2f, 0.3f, 0.1f, 0.2f, 0.3f, 0.1f};
    for (size_t i = 0; i < 7; ++i)
        REQUIRE_THAT(out[2 * i], WithinAbs(expected[i], 1e-6));
    REQUIRE(mixer.is_playing(voice));

    mixer.stop(voice);
    std::ignore = mix(mixer, 1);
    REQUIRE_FALSE(mixer.is_playing(voice));
    REQUIRE(mixer.active_voices() == 0);
}

TEST_CASE("SoundMixer: loops fade in, and stopped voices fade out")
{
    // 10 ms is 10 frames at 1000 Hz.
    SoundMixer mixer(1000);
    const auto id = mixer.add_sound({.sample_rate = 1000,
                                     .samples = std::vector<float>(50, 1)});
    const auto voice = mixer.play_loop(id, 1, -1);

    auto out = mix(mixer, 12);
    REQUIRE_THAT(out[0], WithinAbs(0.1f, 1e-5));
    REQUIRE_THAT(out[2 * 4], WithinAbs(0.5f, 1e-5));
    REQUIRE_THAT(out[2 * 11], WithinAbs(1, 1e-5));

    mixer.stop(voice);
    out = mix(mixer, 12);
    REQUIRE_THAT(out[0], WithinAbs(0.9f, 1e-5));
    REQUIRE_THAT(out[2 * 10], WithinAbs(0, 1e-5));
    REQUIRE_FALSE(mixer.is_playing(voice));
}

TEST_CASE("SoundMixer: set_voice changes a playing voice")
{
    SoundMixer mixer(RATE);
    const auto id = mixer.add_sound(constant(10, 1));
    const auto voice = mixer.play_loop(id, 1, -1);
    std::ignore = mix(mixer, 1);

    mixer.set_voice(voice, 0.5f, 1);
    const auto out = mix(mixer, 1);
    REQUIRE_THAT(out[0], WithinAbs(0, 1e-6));
    REQUIRE_THAT(out[1], WithinAbs(0.5f, 1e-6));

    // Stopped voices are ignored.
    mixer.stop(voice);
    std::ignore = mix(mixer, 1);
    mixer.set_voice(voice, 1, 0);
    mixer.stop(voice);
    REQUIRE(mixer.active_voices() == 0);
}

TEST_CASE("SoundMixer: loops are never replaced by other sounds")
{
    SoundMixer mixer(RATE, 1);
    const auto id = mixer.add_sound(constant(10, 0.1f));
    const auto loop = mixer.play_loop(id);
    REQUIRE(mixer.play(id) == 0);
    REQUIRE(mixer.play_loop(id) == 0);
    REQUIRE(mixer.is_playing(loop));
}

TEST_CASE("SoundMixer: every voice gets its own id")
{
    SoundMixer mixer(RATE);
    const auto id = mixer.add_sound(constant(2, 0.1f));
    const auto a = mixer.play(id);
    const auto b = mixer.play(id);
    REQUIRE(a != 0);
    REQUIRE(b != 0);
    REQUIRE(a != b);
    std::ignore = mix(mixer, 2);
    REQUIRE_FALSE(mixer.is_playing(a));
}
