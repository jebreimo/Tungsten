//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include "Sound.hpp"

namespace Tungsten
{
    /** Identifies a sound added to a SoundMixer or an AudioOutput. */
    using SoundId = uint32_t;

    /** Limits on how a sound is played. */
    struct SoundOptions
    {
        /**
         * The most copies of the sound that play at once; playing another
         * restarts the oldest. Zero means no limit.
         */
        unsigned max_instances = 0;
        /**
         * Seconds that must pass between two starts of the sound; plays
         * that come sooner are ignored. For sounds that may be triggered
         * many times in a row.
         */
        float min_interval = 0;
    };

    /**
     * Mixes any number of playing sounds into interleaved stereo.
     *
     * Not thread-safe: AudioOutput calls mix from the audio thread and
     * serializes access. Usable on its own, e.g. to render to a buffer.
     */
    class SoundMixer
    {
    public:
        /**
         * @param max_voices The most sounds playing at once; playing
         *  another restarts the oldest voice.
         */
        explicit SoundMixer(uint32_t sample_rate = DEFAULT_SAMPLE_RATE,
                            size_t max_voices = 32);

        [[nodiscard]]
        uint32_t sample_rate() const;

        /**
         * Adds a sound that can be played.
         *
         * @throw TungstenException if its sample rate isn't the mixer's.
         */
        SoundId add_sound(Sound sound, const SoundOptions& options = {});

        /**
         * Starts playing sound @a id at @a volume, panned by @a pan from
         * -1 (left) to 1 (right).
         *
         * @throw TungstenException if @a id is unknown.
         */
        void play(SoundId id, float volume = 1, float pan = 0);

        /** Multiplies everything the mixer produces; 0 mutes it. */
        void set_master_volume(float volume);

        /** The number of sounds playing. */
        [[nodiscard]]
        size_t active_voices() const;

        /**
         * Fills @a stereo, interleaved left and right samples, with the
         * next frames of the playing sounds, and advances them. The result
         * is clamped to [-1, 1].
         */
        void mix(std::span<float> stereo);

        /** Stops every sound. */
        void stop_all();

    private:
        struct Entry
        {
            Sound sound;
            SoundOptions options;
            // The frame the sound last started on, if it has.
            int64_t last_start = -1;
        };

        struct Voice
        {
            SoundId sound = 0;
            size_t position = 0;
            float left = 0;
            float right = 0;
            uint64_t start = 0;
        };

        uint32_t sample_rate_;
        size_t max_voices_;
        float master_volume_ = 1;
        uint64_t frames_mixed_ = 0;
        std::vector<Entry> sounds_;
        std::vector<Voice> voices_;
    };
}
