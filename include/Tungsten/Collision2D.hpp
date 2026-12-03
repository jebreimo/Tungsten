//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <optional>
#include <Xyz/Vector.hpp>

namespace Tungsten
{
    /**
     * True if the circles overlap. Circles that only touch don't overlap.
     */
    [[nodiscard]]
    bool circles_overlap(const Xyz::Vector2F& center_a, float radius_a,
                         const Xyz::Vector2F& center_b, float radius_b);

    /**
     * The distance along a ray to where it first touches a circle, or
     * nothing if it doesn't within @a max_distance. The distance is 0 if
     * @a origin is inside the circle.
     *
     * To test a thick ray, such as a beam of half-width w, against a
     * circle, add w to @a radius.
     *
     * @param direction A unit vector.
     */
    [[nodiscard]]
    std::optional<float> ray_circle_distance(const Xyz::Vector2F& origin,
                                             const Xyz::Vector2F& direction,
                                             float max_distance,
                                             const Xyz::Vector2F& center,
                                             float radius);
}
