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
#include <tuple>
#include <utility>
#include <Xyz/Constants.hpp>
#include "Tungsten/TungstenException.hpp"

namespace Tungsten
{
    namespace
    {
        // Constant power: a sound is equally loud wherever it is panned.
        std::pair<float, float> gains(float volume, float pan)
        {
            const auto angle = (std::clamp(pan, -1.0f, 1.0f) + 1)
                               * Xyz::Constants<float>::PI / 4;
            return {volume * std::cos(angle), volume * std::sin(angle)};
        }
    }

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

    VoiceId SoundMixer::play(SoundId id, float volume, float pan)
    {
        return start_voice(id, volume, pan, false);
    }

    VoiceId SoundMixer::play_loop(SoundId id, float volume, float pan)
    {
        return start_voice(id, volume, pan, true);
    }

    void SoundMixer::set_voice(VoiceId voice, float volume, float pan)
    {
        if (auto* v = find_voice(voice))
            std::tie(v->left, v->right) = gains(volume, pan);
    }

    void SoundMixer::stop(VoiceId voice)
    {
        auto* v = find_voice(voice);
        if (!v)
            return;
        v->level_step = -1 / fade_frames();
    }

    bool SoundMixer::is_playing(VoiceId voice) const
    {
        return std::ranges::find(voices_, voice, &Voice::id) != voices_.end();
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
        for (auto& voice : voices_)
            mix_voice(voice, stereo);
        std::erase_if(voices_, [](const Voice& v) { return v.finished; });

        for (auto& sample : stereo)
            sample = std::clamp(sample, -1.0f, 1.0f);
        frames_mixed_ += stereo.size() / 2;
    }

    void SoundMixer::stop_all()
    {
        voices_.clear();
    }

    VoiceId SoundMixer::start_voice(SoundId id, float volume, float pan,
                                    bool loop)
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
                return 0;
        }

        Voice voice{
            .id = next_voice_id_,
            .sound = id,
            .loop = loop,
            .start = frames_mixed_
        };
        std::tie(voice.left, voice.right) = gains(volume, pan);
        if (loop)
        {
            voice.level = 0;
            voice.level_step = 1 / fade_frames();
        }

        // Only one-shot sounds are restarted to make room.
        auto oldest = [](const Voice& a, const Voice& b)
        {
            return a.start < b.start;
        };
        auto replaceable = [](const Voice& v) { return !v.loop; };

        Voice* slot = nullptr;
        if (options.max_instances != 0)
        {
            auto same = voices_ | std::views::filter([&](const Voice& v)
            {
                return v.sound == id;
            });
            if (size_t(std::ranges::distance(same)) >= options.max_instances)
            {
                auto candidates = same | std::views::filter(replaceable);
                if (candidates.empty())
                    return 0;
                slot = &*std::ranges::min_element(candidates, oldest);
            }
        }
        if (!slot && voices_.size() >= max_voices_)
        {
            auto candidates = voices_ | std::views::filter(replaceable);
            if (candidates.empty())
                return 0;
            slot = &*std::ranges::min_element(candidates, oldest);
        }

        entry.last_start = int64_t(frames_mixed_);
        ++next_voice_id_;
        if (slot)
            *slot = voice;
        else
            voices_.push_back(voice);
        return voice.id;
    }

    float SoundMixer::fade_frames() const
    {
        return std::max(LOOP_FADE_TIME * float(sample_rate_), 1.0f);
    }

    SoundMixer::Voice* SoundMixer::find_voice(VoiceId id)
    {
        const auto it = std::ranges::find(voices_, id, &Voice::id);
        return it != voices_.end() ? &*it : nullptr;
    }

    void SoundMixer::mix_voice(Voice& voice, std::span<float> stereo)
    {
        const auto& samples = sounds_[voice.sound].sound.samples;
        if (samples.empty())
        {
            voice.finished = true;
            return;
        }

        const auto frames = stereo.size() / 2;
        const auto left = voice.left * master_volume_;
        const auto right = voice.right * master_volume_;
        for (size_t i = 0; i < frames; ++i)
        {
            if (voice.position == samples.size())
            {
                if (!voice.loop)
                {
                    voice.finished = true;
                    return;
                }
                voice.position = 0;
            }

            if (voice.level_step != 0)
            {
                voice.level += voice.level_step;
                if (voice.level >= 1)
                {
                    voice.level = 1;
                    voice.level_step = 0;
                }
                else if (voice.level <= 0)
                {
                    voice.finished = true;
                    return;
                }
            }

            const auto sample = samples[voice.position++] * voice.level;
            stereo[2 * i] += sample * left;
            stereo[2 * i + 1] += sample * right;
        }
        if (!voice.loop && voice.position == samples.size())
            voice.finished = true;
    }
}
