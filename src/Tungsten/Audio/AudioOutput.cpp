//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Audio/AudioOutput.hpp"

#include <mutex>
#include <string>
#include <vector>
#include <SDL3/SDL.h>
#include "Tungsten/TungstenException.hpp"

namespace Tungsten
{
    struct AudioOutput::Members
    {
        Members(uint32_t sample_rate, size_t max_voices)
            : mixer(sample_rate, max_voices)
        {
            // Enough for any request SDL is likely to make, so the audio
            // thread doesn't have to allocate.
            buffer.reserve(16384);
        }

        // Runs on SDL's audio thread whenever the device needs more data.
        static void SDLCALL feed(void* userdata, SDL_AudioStream* stream,
                                 int additional_amount, int)
        {
            if (additional_amount <= 0)
                return;

            auto& members = *static_cast<Members*>(userdata);
            auto floats = size_t(additional_amount) / sizeof(float);
            floats -= floats % 2;
            members.buffer.resize(floats);
            {
                std::scoped_lock lock(members.mutex);
                members.mixer.mix(members.buffer);
            }
            SDL_PutAudioStreamData(stream, members.buffer.data(),
                                   int(floats * sizeof(float)));
        }

        SoundMixer mixer;
        std::mutex mutex;
        std::vector<float> buffer;
        SDL_AudioStream* stream = nullptr;
    };

    AudioOutput::AudioOutput(uint32_t sample_rate, size_t max_voices)
        : members_(std::make_unique<Members>(sample_rate, max_voices))
    {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
            TUNGSTEN_THROW("Can't initialize audio: "
                           + std::string(SDL_GetError()));
        }

        const SDL_AudioSpec spec{
            .format = SDL_AUDIO_F32,
            .channels = 2,
            .freq = int(sample_rate)
        };
        members_->stream = SDL_OpenAudioDeviceStream(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, Members::feed,
            members_.get());
        if (!members_->stream)
        {
            const std::string error = SDL_GetError();
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            TUNGSTEN_THROW("Can't open the audio device: " + error);
        }
        SDL_ResumeAudioStreamDevice(members_->stream);
    }

    AudioOutput::~AudioOutput()
    {
        // Stops the audio thread before the mixer goes away.
        SDL_DestroyAudioStream(members_->stream);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }

    uint32_t AudioOutput::sample_rate() const
    {
        return members_->mixer.sample_rate();
    }

    SoundId AudioOutput::add_sound(Sound sound, const SoundOptions& options)
    {
        std::scoped_lock lock(members_->mutex);
        return members_->mixer.add_sound(std::move(sound), options);
    }

    VoiceId AudioOutput::play(SoundId id, float volume, float pan)
    {
        std::scoped_lock lock(members_->mutex);
        return members_->mixer.play(id, volume, pan);
    }

    VoiceId AudioOutput::play_loop(SoundId id, float volume, float pan)
    {
        std::scoped_lock lock(members_->mutex);
        return members_->mixer.play_loop(id, volume, pan);
    }

    void AudioOutput::set_voice(VoiceId voice, float volume, float pan)
    {
        std::scoped_lock lock(members_->mutex);
        members_->mixer.set_voice(voice, volume, pan);
    }

    void AudioOutput::stop(VoiceId voice)
    {
        std::scoped_lock lock(members_->mutex);
        members_->mixer.stop(voice);
    }

    bool AudioOutput::is_playing(VoiceId voice) const
    {
        std::scoped_lock lock(members_->mutex);
        return members_->mixer.is_playing(voice);
    }

    void AudioOutput::set_master_volume(float volume)
    {
        std::scoped_lock lock(members_->mutex);
        members_->mixer.set_master_volume(volume);
    }

    void AudioOutput::stop_all()
    {
        std::scoped_lock lock(members_->mutex);
        members_->mixer.stop_all();
    }
}
