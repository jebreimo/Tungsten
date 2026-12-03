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
#include <random>
#include <Xyz/Constants.hpp>
#include "Tungsten/TungstenException.hpp"

namespace Tungsten
{
    namespace
    {
        constexpr float TWO_PI = 2 * Xyz::Constants<float>::PI;

        // The waveform's value at phase in [0, 1).
        float wave(const ToneParams& params, float phase, float noise)
        {
            switch (params.waveform)
            {
            case Waveform::SINE:
                return std::sin(TWO_PI * phase);
            case Waveform::SQUARE:
                return phase < params.duty ? 1.0f : -1.0f;
            case Waveform::TRIANGLE:
                return 1 - 4 * std::abs(phase - 0.5f);
            case Waveform::SAWTOOTH:
                return 2 * phase - 1;
            case Waveform::NOISE:
                return noise;
            }
            return 0;
        }

        float envelope(const ToneParams& params, float t)
        {
            if (t < params.attack)
                return t / params.attack;
            t -= params.attack;
            if (t < params.sustain)
                return 1;
            t -= params.sustain;
            if (params.release <= 0)
                return 0;
            return std::max(1 - t / params.release, 0.0f);
        }

        float frequency_at(const ToneParams& params, float fraction)
        {
            const auto start = params.start_frequency;
            const auto end = params.end_frequency;
            if (start == end)
                return start;
            if (start > 0 && end > 0)
                return start * std::pow(end / start, fraction);
            return start + (end - start) * fraction;
        }
    }

    Sound synthesize(const ToneParams& params, uint32_t sample_rate,
                     uint32_t seed)
    {
        const auto duration = std::max(params.attack, 0.0f)
                              + std::max(params.sustain, 0.0f)
                              + std::max(params.release, 0.0f);
        const auto count = size_t(std::lround(duration * float(sample_rate)));

        Sound sound{.sample_rate = sample_rate};
        sound.samples.resize(count);

        std::minstd_rand random(seed);
        std::uniform_real_distribution<float> unit(-1, 1);
        float noise = unit(random);
        float phase = 0;
        for (size_t i = 0; i < count; ++i)
        {
            const auto t = float(i) / float(sample_rate);
            const auto fraction = duration > 0 ? t / duration : 0;
            sound.samples[i] = wave(params, phase, noise)
                               * envelope(params, t) * params.volume;

            phase += frequency_at(params, fraction) / float(sample_rate);
            if (phase >= 1)
            {
                phase -= std::floor(phase);
                noise = unit(random);
            }
        }
        return sound;
    }

    void mix_into(Sound& target, const Sound& source, float offset,
                  float gain)
    {
        if (target.sample_rate != source.sample_rate)
            TUNGSTEN_THROW("mix_into: the sounds' sample rates differ.");

        const auto start = size_t(std::lround(std::max(offset, 0.0f)
                                              * float(target.sample_rate)));
        if (target.samples.size() < start + source.samples.size())
            target.samples.resize(start + source.samples.size());
        for (size_t i = 0; i < source.samples.size(); ++i)
            target.samples[start + i] += source.samples[i] * gain;
    }
}
