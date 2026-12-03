//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <cstdint>
#include <random>
#include <vector>
#include <Xyz/Constants.hpp>
#include <Xyz/Vector.hpp>
#include "SpriteSystem.hpp"

namespace Tungsten
{
    /**
     * The properties shared by all particles of one kind, and how a burst
     * of them is emitted.
     */
    struct ParticleType
    {
        /** The number of particles in a burst. */
        unsigned count = 16;
        /**
         * The centre of the emission cone, in radians counter-clockwise
         * from +x.
         */
        float direction = 0;
        /** The full angle of the emission cone; 2π emits in all directions. */
        float spread = 2 * Xyz::Constants<float>::PI;
        /** The initial speed is chosen uniformly from [min, max]. */
        float min_speed = 1;
        float max_speed = 4;
        /** The lifetime, in seconds, is chosen uniformly from [min, max]. */
        float min_lifetime = 0.3f;
        float max_lifetime = 0.6f;
        /** The size at birth and at death; it changes linearly. */
        float start_size = 0.3f;
        float end_size = 0;
        /**
         * Lengthens the particle along its velocity by this much per unit
         * of speed, for sparks and streaks. Zero keeps it square.
         */
        float stretch = 0;
        /** The colour at birth and at death, in sRGB with straight alpha. */
        Xyz::Vector4F start_color = {1, 1, 1, 1};
        Xyz::Vector4F end_color = {1, 1, 1, 0};
        /** The fraction of the velocity lost per second, exponentially. */
        float drag = 0;
        /** A constant acceleration, such as gravity. */
        Xyz::Vector2F acceleration;
        /** The part of the sprite material's texture the particles show. */
        Xyz::Vector4F tex_rect = {0, 0, 1, 1};
    };

    /**
     * A fixed-capacity set of short-lived particles moving in the xy plane,
     * emitted in bursts and drawn as sprites.
     *
     * Particles are purely visual: they are advanced with the frame time,
     * and their randomness comes from the system's own generator. The
     * system needs no GL context; append_sprites produces the instances
     * for a SpriteSystem batch.
     */
    class ParticleSystem
    {
    public:
        /**
         * @throw TungstenException if there are more than 65536 types.
         */
        ParticleSystem(std::vector<ParticleType> types, size_t capacity,
                       uint32_t seed = 1);

        [[nodiscard]]
        const std::vector<ParticleType>& types() const;

        [[nodiscard]]
        size_t capacity() const;

        /** The number of live particles. */
        [[nodiscard]]
        size_t size() const;

        /**
         * Emits a burst of particles of type @a type at @a position,
         * with the emission cone turned by @a rotation radians. Particles
         * that don't fit are dropped. Returns the number emitted.
         *
         * @throw TungstenException if @a type is not a particle type.
         */
        size_t burst(uint16_t type, const Xyz::Vector3F& position,
                     float rotation = 0);

        /** Ages and moves the particles, and removes the expired ones. */
        void update(float dt);

        /** Appends a sprite for each particle to @a sprites. */
        void append_sprites(std::vector<SpriteInstance>& sprites) const;

        void clear();

    private:
        struct Particle
        {
            Xyz::Vector2F position;
            Xyz::Vector2F velocity;
            float z = 0;
            float age = 0;
            float lifetime = 0;
            uint16_t type = 0;
        };

        std::vector<ParticleType> types_;
        std::vector<Particle> particles_;
        size_t capacity_;
        std::minstd_rand random_;
        // Each type's velocity factor for the latest step's drag. Kept as
        // a member to avoid reallocating it every update.
        std::vector<float> drag_factors_;
    };
}
