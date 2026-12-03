//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <span>
#include "SoundSynth.hpp"

namespace Tungsten
{
    /** One note in a track. */
    struct Note
    {
        /** When the note starts, in beats from the start of the track. */
        float start = 0;
        /** How long the note is held, in beats. */
        float length = 1;
        /** The MIDI note number: 60 is middle C, 69 is A at 440 Hz. */
        int pitch = 69;
        /** Multiplies the instrument's volume. */
        float volume = 1;
    };

    /** How the notes of a track sound. */
    struct Instrument
    {
        Waveform waveform = Waveform::SQUARE;
        /** The fraction of each period a square wave is high. */
        float duty = 0.5f;
        /** Seconds to rise from silence to full volume. */
        float attack = 0.005f;
        /** Seconds to fade out after the note ends. */
        float release = 0.05f;
        /** The peak amplitude of a note at volume 1. */
        float volume = 0.3f;
        /**
         * How far the pitch slides during each note, in semitones; e.g.
         * -24 makes a sine wave into a kick drum.
         */
        float pitch_slide = 0;
    };

    /** The frequency in Hz of MIDI note @a pitch, in equal temperament. */
    [[nodiscard]]
    float midi_to_frequency(float pitch);

    /**
     * Renders @a notes played on @a instrument into a sound exactly
     * @a beats long at @a bpm beats per minute. Whatever sounds past the
     * end, such as a last note's release, wraps around to the start, so
     * the sound loops seamlessly.
     *
     * Render each track of a piece with its own instrument, and layer them
     * with mix_into.
     */
    [[nodiscard]]
    Sound render_notes(std::span<const Note> notes,
                       const Instrument& instrument,
                       float bpm, float beats,
                       uint32_t sample_rate = DEFAULT_SAMPLE_RATE);
}
