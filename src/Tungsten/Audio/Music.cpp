//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Audio/Music.hpp"

#include <algorithm>
#include <cmath>

namespace Tungsten
{
    float midi_to_frequency(float pitch)
    {
        return 440 * std::pow(2.0f, (pitch - 69) / 12);
    }

    Sound render_notes(std::span<const Note> notes,
                       const Instrument& instrument,
                       float bpm, float beats,
                       uint32_t sample_rate)
    {
        const auto seconds_per_beat = 60 / bpm;
        const auto length = size_t(std::lround(beats * seconds_per_beat
                                               * float(sample_rate)));
        Sound result{.sample_rate = sample_rate};
        result.samples.resize(length);
        if (length == 0)
            return result;

        for (size_t i = 0; i < notes.size(); ++i)
        {
            const auto& note = notes[i];
            const auto duration = note.length * seconds_per_beat;
            const auto frequency = midi_to_frequency(float(note.pitch));
            const auto tone = synthesize({
                .waveform = instrument.waveform,
                .start_frequency = frequency,
                .end_frequency = midi_to_frequency(float(note.pitch)
                                                   + instrument.pitch_slide),
                .duty = instrument.duty,
                .attack = std::min(instrument.attack, duration),
                .sustain = std::max(duration - instrument.attack, 0.0f),
                .release = instrument.release,
                .volume = instrument.volume * note.volume
            }, sample_rate, uint32_t(i + 1));

            // Wrapped, so that whatever passes the end lands at the start.
            auto position = size_t(std::lround(note.start * seconds_per_beat
                                               * float(sample_rate)))
                            % length;
            for (const auto sample : tone.samples)
            {
                result.samples[position] += sample;
                if (++position == length)
                    position = 0;
            }
        }
        return result;
    }
}
