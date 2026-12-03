//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Collision2D.hpp"

#include <cmath>

namespace Tungsten
{
    namespace
    {
        float dot(const Xyz::Vector2F& a, const Xyz::Vector2F& b)
        {
            return a[0] * b[0] + a[1] * b[1];
        }
    }

    bool circles_overlap(const Xyz::Vector2F& center_a, float radius_a,
                         const Xyz::Vector2F& center_b, float radius_b)
    {
        const auto d = center_a - center_b;
        const auto r = radius_a + radius_b;
        return dot(d, d) < r * r;
    }

    std::optional<float> ray_circle_distance(const Xyz::Vector2F& origin,
                                             const Xyz::Vector2F& direction,
                                             float max_distance,
                                             const Xyz::Vector2F& center,
                                             float radius)
    {
        // Solves |origin + t * direction - center| = radius for the
        // smallest t.
        const auto m = origin - center;
        const auto c = dot(m, m) - radius * radius;
        if (c <= 0)
            return 0.0f;

        const auto b = dot(m, direction);
        // Outside the circle and pointing away from it.
        if (b >= 0)
            return {};

        const auto discriminant = b * b - c;
        if (discriminant < 0)
            return {};

        const auto t = -b - std::sqrt(discriminant);
        if (t > max_distance)
            return {};
        return t;
    }
}
