//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Rendering/ParticleSystem.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include "Tungsten/TungstenException.hpp"

namespace Tungsten
{
    namespace
    {
        float uniform(std::minstd_rand& random, float min, float max)
        {
            return std::uniform_real_distribution<float>(min, max)(random);
        }

        Xyz::Vector4F lerp(const Xyz::Vector4F& a, const Xyz::Vector4F& b,
                           float t)
        {
            return a + (b - a) * t;
        }
    }

    ParticleSystem::ParticleSystem(std::vector<ParticleType> types,
                                   size_t capacity,
                                   uint32_t seed)
        : types_(std::move(types)),
          capacity_(capacity),
          random_(seed)
    {
        if (types_.size() > std::numeric_limits<uint16_t>::max() + size_t(1))
            TUNGSTEN_THROW("Too many particle types.");
        particles_.reserve(capacity_);
        drag_factors_.resize(types_.size());
    }

    const std::vector<ParticleType>& ParticleSystem::types() const
    {
        return types_;
    }

    size_t ParticleSystem::capacity() const
    {
        return capacity_;
    }

    size_t ParticleSystem::size() const
    {
        return particles_.size();
    }

    size_t ParticleSystem::burst(uint16_t type, const Xyz::Vector3F& position,
                                 float rotation)
    {
        if (type >= types_.size())
            TUNGSTEN_THROW("Invalid particle type: " + std::to_string(type));

        const auto& t = types_[type];
        const auto count = std::min<size_t>(t.count,
                                            capacity_ - particles_.size());
        for (size_t i = 0; i < count; ++i)
        {
            const auto angle = t.direction + rotation
                               + t.spread * uniform(random_, -0.5f, 0.5f);
            const auto speed = uniform(random_, t.min_speed, t.max_speed);
            particles_.push_back({
                .position = {position[0], position[1]},
                .velocity = {std::cos(angle) * speed,
                             std::sin(angle) * speed},
                .z = position[2],
                .lifetime = uniform(random_, t.min_lifetime, t.max_lifetime),
                .type = type
            });
        }
        return count;
    }

    void ParticleSystem::update(float dt)
    {
        for (size_t i = 0; i < types_.size(); ++i)
            drag_factors_[i] = std::exp(-types_[i].drag * dt);

        size_t i = 0;
        while (i < particles_.size())
        {
            auto& p = particles_[i];
            p.age += dt;
            if (p.age >= p.lifetime)
            {
                // The moved particle hasn't been updated yet, so i stays.
                p = particles_.back();
                particles_.pop_back();
                continue;
            }

            const auto& type = types_[p.type];
            p.velocity = p.velocity * drag_factors_[p.type]
                         + type.acceleration * dt;
            p.position += p.velocity * dt;
            ++i;
        }
    }

    void ParticleSystem::append_sprites(
        std::vector<SpriteInstance>& sprites) const
    {
        for (const auto& p : particles_)
        {
            const auto& type = types_[p.type];
            const auto t = p.lifetime > 0 ? p.age / p.lifetime : 1.0f;
            const auto size = std::lerp(type.start_size, type.end_size, t);

            SpriteInstance sprite{
                .position = {p.position[0], p.position[1], p.z},
                .size = {size, size},
                .color = lerp(type.start_color, type.end_color, t),
                .tex_rect = type.tex_rect
            };
            if (type.stretch > 0)
            {
                const auto& v = p.velocity;
                const auto speed = std::sqrt(v[0] * v[0] + v[1] * v[1]);
                sprite.size[1] += speed * type.stretch;
                // A sprite's length is along its y axis.
                sprite.rotation = std::atan2(v[1], v[0])
                                  - Xyz::Constants<float>::PI / 2;
            }
            sprites.push_back(sprite);
        }
    }

    void ParticleSystem::clear()
    {
        particles_.clear();
    }
}
