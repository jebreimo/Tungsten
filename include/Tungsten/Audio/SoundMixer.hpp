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

    /**
     * Identifies one playing copy of a sound. Ids are never reused; zero
     * means none.
     */
    using VoiceId = uint64_t;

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
        /** Seconds over which loops fade in, and voices fade out on stop. */
        static constexpr float LOOP_FADE_TIME = 0.01f;

        /**
         * @param max_voices The most sounds playing at once. Playing
         *  another restarts the oldest voice that isn't a loop.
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
         * Starts playing sound @a id once, at @a volume, panned by @a pan
         * from -1 (left) to 1 (right). Returns the new voice, or zero if
         * the sound's options or the voice limit prevented it.
         *
         * @throw TungstenException if @a id is unknown.
         */
        VoiceId play(SoundId id, float volume = 1, float pan = 0);

        /**
         * Starts playing sound @a id over and over until it is stopped.
         * It fades in briefly, so it can start anywhere without a click.
         * Loops are never restarted to make room for other sounds.
         * Returns the new voice, or zero if every voice is a loop.
         *
         * @throw TungstenException if @a id is unknown.
         */
        VoiceId play_loop(SoundId id, float volume = 1, float pan = 0);

        /**
         * Changes a playing voice's volume and pan. Does nothing if it has
         * stopped.
         */
        void set_voice(VoiceId voice, float volume, float pan);

        /**
         * Stops a voice after a brief fade. Does nothing if it has already
         * stopped.
         */
        void stop(VoiceId voice);

        /** True until the voice has finished, or faded out after stop. */
        [[nodiscard]]
        bool is_playing(VoiceId voice) const;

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

        /** Stops every sound at once. */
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
            VoiceId id = 0;
            SoundId sound = 0;
            bool loop = false;
            size_t position = 0;
            float left = 0;
            float right = 0;
            // A fade multiplies the gains by level, which changes by
            // level_step per frame until it reaches 1, or 0 and the voice
            // ends.
            float level = 1;
            float level_step = 0;
            bool finished = false;
            uint64_t start = 0;
        };

        VoiceId start_voice(SoundId id, float volume, float pan, bool loop);

        [[nodiscard]]
        float fade_frames() const;

        Voice* find_voice(VoiceId id);

        void mix_voice(Voice& voice, std::span<float> stereo);

        uint32_t sample_rate_;
        size_t max_voices_;
        float master_volume_ = 1;
        uint64_t frames_mixed_ = 0;
        VoiceId next_voice_id_ = 1;
        std::vector<Entry> sounds_;
        std::vector<Voice> voices_;
    };
}
