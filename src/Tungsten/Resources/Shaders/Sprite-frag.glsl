//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-02.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#version 300 es

#ifdef GL_ES
precision highp float;
#endif

#include "Tungsten/ColorSpace.glsl"

in vec2 v_tex_coord;
in vec4 v_color;

// White when the material has no texture.
uniform sampler2D u_texture;

out vec4 frag_color;

void main()
{
    vec4 color = texture(u_texture, v_tex_coord) * v_color;
    // Most of a round sprite's quad is empty; skip blending it.
    if (color.a == 0.0)
        discard;
    frag_color = vec4(linear_to_srgb(color.rgb), color.a);
}
