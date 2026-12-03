//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Collision2D.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace Tungsten;
using Catch::Matchers::WithinAbs;

TEST_CASE("Collision2D: circles overlap when closer than their radii")
{
    REQUIRE(circles_overlap({0, 0}, 1, {1.5f, 0}, 1));
    REQUIRE(circles_overlap({0, 0}, 0.1f, {0, 0}, 0.1f));
    REQUIRE_FALSE(circles_overlap({0, 0}, 1, {2, 0}, 1));
    REQUIRE_FALSE(circles_overlap({0, 0}, 1, {2, 2}, 1));
}

TEST_CASE("Collision2D: a ray reports the distance to the near side")
{
    const auto t = ray_circle_distance({0, 0}, {1, 0}, 10, {5, 0}, 1);
    REQUIRE(t);
    REQUIRE_THAT(*t, WithinAbs(4, 1e-5));

    // Off-centre: the circle is entered at x = 5 - sqrt(1 - 0.6²) = 4.2.
    const auto u = ray_circle_distance({0, 0.6f}, {1, 0}, 10, {5, 0}, 1);
    REQUIRE(u);
    REQUIRE_THAT(*u, WithinAbs(4.2f, 1e-5));
}

TEST_CASE("Collision2D: a ray misses circles beside, behind or beyond it")
{
    REQUIRE_FALSE(ray_circle_distance({0, 0}, {1, 0}, 10, {5, 1.5f}, 1));
    REQUIRE_FALSE(ray_circle_distance({0, 0}, {-1, 0}, 10, {5, 0}, 1));
    REQUIRE_FALSE(ray_circle_distance({0, 0}, {1, 0}, 3.9f, {5, 0}, 1));
}

TEST_CASE("Collision2D: a ray starting inside a circle hits at once")
{
    const auto t = ray_circle_distance({4.5f, 0}, {-1, 0}, 10, {5, 0}, 1);
    REQUIRE(t);
    REQUIRE(*t == 0);
}
