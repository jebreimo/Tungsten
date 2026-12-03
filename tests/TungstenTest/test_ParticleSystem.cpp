//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Rendering/ParticleSystem.hpp"

#include <cmath>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "Tungsten/TungstenException.hpp"

using namespace Tungsten;
using Catch::Matchers::WithinAbs;

namespace
{
    constexpr auto PI = Xyz::Constants<float>::PI;

    // Particles that all fly along +x at speed 2 and live one second.
    ParticleType make_straight_type()
    {
        return {
            .count = 4,
            .spread = 0,
            .min_speed = 2,
            .max_speed = 2,
            .min_lifetime = 1,
            .max_lifetime = 1
        };
    }

    std::vector<SpriteInstance> sprites_of(const ParticleSystem& system)
    {
        std::vector<SpriteInstance> sprites;
        system.append_sprites(sprites);
        return sprites;
    }
}

TEST_CASE("ParticleSystem: a burst emits the type's count, up to capacity")
{
    ParticleSystem system({make_straight_type()}, 6);
    REQUIRE(system.burst(0, {0, 0, 0}) == 4);
    REQUIRE(system.burst(0, {0, 0, 0}) == 2);
    REQUIRE(system.size() == 6);
    REQUIRE(system.burst(0, {0, 0, 0}) == 0);

    system.clear();
    REQUIRE(system.size() == 0);
}

TEST_CASE("ParticleSystem: particles move, age and expire")
{
    ParticleSystem system({make_straight_type()}, 16);
    system.burst(0, {1, 2, 3}, PI / 2);

    system.update(0.25f);
    auto sprites = sprites_of(system);
    REQUIRE(sprites.size() == 4);
    REQUIRE_THAT(sprites[0].position[0], WithinAbs(1, 1e-5));
    REQUIRE_THAT(sprites[0].position[1], WithinAbs(2.5f, 1e-5));
    REQUIRE_THAT(sprites[0].position[2], WithinAbs(3, 1e-5));

    system.update(0.8f);
    REQUIRE(system.size() == 0);
}

TEST_CASE("ParticleSystem: size and colour change over the lifetime")
{
    auto type = make_straight_type();
    type.count = 1;
    type.start_size = 1;
    type.end_size = 3;
    type.start_color = {1, 0, 0, 1};
    type.end_color = {0, 0, 1, 0};
    ParticleSystem system({type}, 4);
    system.burst(0, {0, 0, 0});

    system.update(0.5f);
    const auto sprite = sprites_of(system).at(0);
    REQUIRE_THAT(sprite.size[0], WithinAbs(2, 1e-5));
    REQUIRE_THAT(sprite.size[1], WithinAbs(2, 1e-5));
    REQUIRE_THAT(sprite.color[0], WithinAbs(0.5f, 1e-5));
    REQUIRE_THAT(sprite.color[2], WithinAbs(0.5f, 1e-5));
    REQUIRE_THAT(sprite.color[3], WithinAbs(0.5f, 1e-5));
}

TEST_CASE("ParticleSystem: drag and acceleration change the velocity")
{
    auto type = make_straight_type();
    type.count = 1;
    type.drag = 1;
    type.acceleration = {0, -10};
    ParticleSystem system({type}, 4);
    system.burst(0, {0, 0, 0});

    system.update(0.1f);
    const auto sprite = sprites_of(system).at(0);
    const auto vx = 2 * std::exp(-0.1f);
    REQUIRE_THAT(sprite.position[0], WithinAbs(vx * 0.1f, 1e-5));
    REQUIRE_THAT(sprite.position[1], WithinAbs(-1 * 0.1f, 1e-5));
}

TEST_CASE("ParticleSystem: stretched particles lie along their velocity")
{
    auto type = make_straight_type();
    type.count = 1;
    type.start_size = 0.5f;
    type.end_size = 0.5f;
    type.stretch = 0.25f;
    ParticleSystem system({type}, 4);
    system.burst(0, {0, 0, 0});

    const auto sprite = sprites_of(system).at(0);
    REQUIRE_THAT(sprite.size[0], WithinAbs(0.5f, 1e-5));
    REQUIRE_THAT(sprite.size[1], WithinAbs(1, 1e-5));
    REQUIRE_THAT(sprite.rotation, WithinAbs(-PI / 2, 1e-5));
}

TEST_CASE("ParticleSystem: the cone's spread and the speeds are respected")
{
    ParticleType type{
        .count = 200,
        .direction = PI / 2,
        .spread = PI / 2,
        .min_speed = 1,
        .max_speed = 3
    };
    ParticleSystem system({type}, 200, 42);
    system.burst(0, {0, 0, 0});
    system.update(1e-3f);

    for (const auto& sprite : sprites_of(system))
    {
        const auto x = sprite.position[0] / 1e-3f;
        const auto y = sprite.position[1] / 1e-3f;
        const auto speed = std::sqrt(x * x + y * y);
        REQUIRE(speed >= 1 - 1e-2f);
        REQUIRE(speed <= 3 + 1e-2f);
        // Within 45° of straight up.
        REQUIRE(y >= std::abs(x) - 1e-2f);
    }
}

TEST_CASE("ParticleSystem: an unknown type throws")
{
    ParticleSystem system({make_straight_type()}, 4);
    REQUIRE_THROWS_AS(system.burst(1, {0, 0, 0}), TungstenException);
}
