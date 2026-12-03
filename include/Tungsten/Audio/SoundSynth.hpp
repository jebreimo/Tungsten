//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include "Sound.hpp"

namespace Tungsten
{
    enum class Waveform
    {
        SINE,
        SQUARE,
        TRIANGLE,
        SAWTOOTH,
        /**
         * Random values, held for one period: the frequency sets how
         * coarse the noise sounds.
         */
        NOISE
    };

    /**
     * A tone for a retro sound effect: one waveform whose pitch slides
     * from start_frequency to end_frequency, shaped by an
     * attack-sustain-release envelope.
     */
    struct ToneParams
    {
        Waveform waveform = Waveform::SQUARE;
        /** In Hz. The pitch slides exponentially from start to end. */
        float start_frequency = 440;
        float end_frequency = 440;
        /** The fraction of each period a square wave is high. */
        float duty = 0.5f;
        /** Seconds to rise from silence to full volume. */
        float attack = 0.005f;
        /** Seconds at full volume. */
        float sustain = 0.05f;
        /** Seconds to fade from full volume to silence. */
        float release = 0.1f;
        /** The peak amplitude, in [0, 1]. */
        float volume = 0.5f;
    };

    /**
     * Generates the tone described by @a params. Noise is generated from
     * @a seed, so the same parameters always give the same sound.
     */
    [[nodiscard]]
    Sound synthesize(const ToneParams& params,
                     uint32_t sample_rate = DEFAULT_SAMPLE_RATE,
                     uint32_t seed = 1);

    /**
     * Adds @a source, scaled by @a gain, to @a target, starting
     * @a offset seconds into it. @a target is lengthened if needed. For
     * layering tones into richer sounds.
     *
     * @throw TungstenException if the sample rates differ.
     */
    void mix_into(Sound& target, const Sound& source, float offset = 0,
                  float gain = 1);
}
