//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Audio/SoundMixer.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <Xyz/Constants.hpp>
#include "Tungsten/TungstenException.hpp"

namespace Tungsten
{
    SoundMixer::SoundMixer(uint32_t sample_rate, size_t max_voices)
        : sample_rate_(sample_rate),
          max_voices_(std::max<size_t>(max_voices, 1))
    {
        voices_.reserve(max_voices_);
    }

    uint32_t SoundMixer::sample_rate() const
    {
        return sample_rate_;
    }

    SoundId SoundMixer::add_sound(Sound sound, const SoundOptions& options)
    {
        if (sound.sample_rate != sample_rate_)
            TUNGSTEN_THROW("SoundMixer: the sound's sample rate is wrong.");
        sounds_.push_back({std::move(sound), options});
        return SoundId(sounds_.size() - 1);
    }

    void SoundMixer::play(SoundId id, float volume, float pan)
    {
        if (id >= sounds_.size())
            TUNGSTEN_THROW("SoundMixer: unknown sound id.");

        auto& entry = sounds_[id];
        const auto& options = entry.options;
        if (options.min_interval > 0 && entry.last_start >= 0)
        {
            // In whole frames, so 0.1 s is exactly 10 frames at 100 Hz.
            const auto min_frames = uint64_t(std::llround(
                double(options.min_interval) * double(sample_rate_)));
            if (frames_mixed_ - uint64_t(entry.last_start) < min_frames)
                return;
        }
        entry.last_start = int64_t(frames_mixed_);

        // Constant power: the sound is equally loud wherever it is panned.
        const auto angle = (std::clamp(pan, -1.0f, 1.0f) + 1)
                           * Xyz::Constants<float>::PI / 4;
        Voice voice{
            .sound = id,
            .left = volume * std::cos(angle),
            .right = volume * std::sin(angle),
            .start = frames_mixed_
        };

        auto oldest = [](const Voice& a, const Voice& b)
        {
            return a.start < b.start;
        };

        if (options.max_instances != 0)
        {
            const auto instances = std::ranges::count(voices_, id,
                                                      &Voice::sound);
            if (size_t(instances) >= options.max_instances)
            {
                auto same = voices_ | std::views::filter([&](const Voice& v)
                {
                    return v.sound == id;
                });
                *std::ranges::min_element(same, oldest) = voice;
                return;
            }
        }

        if (voices_.size() >= max_voices_)
            *std::ranges::min_element(voices_, oldest) = voice;
        else
            voices_.push_back(voice);
    }

    void SoundMixer::set_master_volume(float volume)
    {
        master_volume_ = std::max(volume, 0.0f);
    }

    size_t SoundMixer::active_voices() const
    {
        return voices_.size();
    }

    void SoundMixer::mix(std::span<float> stereo)
    {
        std::ranges::fill(stereo, 0.0f);
        const auto frames = stereo.size() / 2;

        for (auto& voice : voices_)
        {
            const auto& samples = sounds_[voice.sound].sound.samples;
            const auto count = std::min(frames,
                                        samples.size() - voice.position);
            const auto left = voice.left * master_volume_;
            const auto right = voice.right * master_volume_;
            for (size_t i = 0; i < count; ++i)
            {
                const auto sample = samples[voice.position + i];
                stereo[2 * i] += sample * left;
                stereo[2 * i + 1] += sample * right;
            }
            voice.position += count;
        }

        std::erase_if(voices_, [&](const Voice& voice)
        {
            const auto& samples = sounds_[voice.sound].sound.samples;
            return voice.position >= samples.size();
        });

        for (auto& sample : stereo)
            sample = std::clamp(sample, -1.0f, 1.0f);
        frames_mixed_ += frames;
    }

    void SoundMixer::stop_all()
    {
        voices_.clear();
    }
}
