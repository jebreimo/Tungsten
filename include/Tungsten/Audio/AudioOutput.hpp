//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <memory>
#include "SoundMixer.hpp"

namespace Tungsten
{
    /**
     * Plays sounds on the default audio device: a SoundMixer that SDL's
     * audio thread draws stereo output from.
     *
     * Initializes SDL's audio subsystem for as long as it exists. All
     * member functions may be called from any thread.
     */
    class AudioOutput
    {
    public:
        /**
         * Opens the default playback device and starts it.
         *
         * @throw TungstenException if there is no audio device, or it
         *  can't be opened.
         */
        explicit AudioOutput(uint32_t sample_rate = DEFAULT_SAMPLE_RATE,
                             size_t max_voices = 32);

        ~AudioOutput();

        AudioOutput(const AudioOutput&) = delete;

        AudioOutput& operator=(const AudioOutput&) = delete;

        [[nodiscard]]
        uint32_t sample_rate() const;

        /** See SoundMixer::add_sound. */
        SoundId add_sound(Sound sound, const SoundOptions& options = {});

        /** See SoundMixer::play. */
        VoiceId play(SoundId id, float volume = 1, float pan = 0);

        /** See SoundMixer::play_loop. */
        VoiceId play_loop(SoundId id, float volume = 1, float pan = 0);

        /** See SoundMixer::set_voice. */
        void set_voice(VoiceId voice, float volume, float pan);

        /** See SoundMixer::stop. */
        void stop(VoiceId voice);

        /** See SoundMixer::is_playing. */
        [[nodiscard]]
        bool is_playing(VoiceId voice) const;

        /** See SoundMixer::set_master_volume. */
        void set_master_volume(float volume);

        /** Stops every sound. */
        void stop_all();

    private:
        struct Members;
        std::unique_ptr<Members> members_;
    };
}
