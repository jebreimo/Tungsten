//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <cstdint>
#include <vector>

namespace Tungsten
{
    /** The sample rate Tungsten's audio classes use unless told otherwise. */
    inline constexpr uint32_t DEFAULT_SAMPLE_RATE = 48000;

    /** A mono sound in memory, with samples in [-1, 1]. */
    struct Sound
    {
        uint32_t sample_rate = DEFAULT_SAMPLE_RATE;
        std::vector<float> samples;

        /** The length in seconds. */
        [[nodiscard]]
        float duration() const
        {
            return sample_rate == 0
                   ? 0.0f
                   : float(samples.size()) / float(sample_rate);
        }
    };
}
