//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-02.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#version 300 es

#ifdef GL_ES
precision highp int;
precision highp float;
#endif

#include "Tungsten/ColorSpace.glsl"

// A corner of the unit square, -0.5 to 0.5.
layout (location = 0) in vec2 a_position;

// The per-instance attributes, as packed by SpriteInstance.
layout (location = 9) in vec4 a_center_rotation; // xyz = centre, w = radians
layout (location = 10) in vec2 a_size;
layout (location = 11) in vec4 a_color;          // sRGB, straight alpha
layout (location = 12) in vec4 a_tex_rect;       // (u0, v0, u1, v1)

// binding 0 — per-frame. Only the prefix that is read is declared.
layout (std140) uniform PerFrame
{
    mat4 u_view;
    mat4 u_projection;
};

// binding 2 — per-draw. Applies to every instance.
layout (std140) uniform PerDraw
{
    mat4 u_model;
};

out vec2 v_tex_coord;
out vec4 v_color;

void main()
{
    float c = cos(a_center_rotation.w);
    float s = sin(a_center_rotation.w);
    vec2 corner = a_position * a_size;
    corner = vec2(c * corner.x - s * corner.y, s * corner.x + c * corner.y);

    v_tex_coord = mix(a_tex_rect.xy, a_tex_rect.zw, a_position + 0.5);
    v_color = vec4(srgb_to_linear(a_color.rgb), a_color.a);
    gl_Position = u_projection * u_view * u_model
                  * vec4(a_center_rotation.xyz + vec3(corner, 0.0), 1.0);
}
