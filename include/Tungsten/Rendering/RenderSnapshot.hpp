//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-06-27.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include <Xyz/Matrix.hpp>
#include <Xyz/Vector.hpp>

#include "../Resources/LightData.hpp"
#include "RenderItem.hpp"

namespace Tungsten
{
    /**
     * One skin's joint matrices: a range of RenderSnapshot::joint_matrices.
     */
    struct SkinPalette
    {
        uint32_t first_joint = 0;
        uint32_t joint_count = 0;
    };

    /**
     * The immutable hand-off between the scene graph and the renderer.
     * SnapshotBuilder fills the caller's back buffer; after the
     * swap the renderer reads the front buffer and never observes half-built
     * state. "Immutable" is by convention (the renderer only reads it), not by
     * const members: the same instances are reused across frames, so the fields
     * are plain and reassignable.
     *
     * Items are split into the two passes the renderer draws in order: opaque
     * first (front-to-back, sorted by sort_key for state-change batching), then
     * transparent (back-to-front for correct blending).
     *
     * The scalar/light fields below are the CPU-side mirror of the per-frame
     * UBO (binding 0) the renderer uploads once per frame; the trailing
     * comments map each to its u_* slot in the shaders' PerFrame block. Being
     * that mirror, its colours are linear — the conversion from the sRGB a
     * caller authors in happens on the way in, not here.
     */
    struct RenderSnapshot
    {
        std::vector<RenderItem> opaque_items;
        std::vector<RenderItem> transparent_items;
        Xyz::Matrix4F view_matrix;        // u_view
        Xyz::Matrix4F projection_matrix;  // u_projection
        Xyz::Vector3F camera_position;    // u_camera_pos.xyz (world space)
        /** Linear, like every colour in the per-frame block. A value picked
         *  by eye is sRGB and has to go through srgb_to_linear first. */
        Xyz::Vector3F ambient_light;      // u_ambient_light.rgb
        std::vector<LightData> lights;    // u_lights / u_light_count
        float time = 0.0f;                // u_camera_pos.w
        /** Every skin's joint matrices, in world space: each joint's world
         *  transform times its inverse bind matrix. */
        std::vector<Xyz::Matrix4F> joint_matrices;
        /** The skins in joint_matrices, one per Skin drawn this frame; a
         *  skinned item names its palette by index. */
        std::vector<SkinPalette> skin_palettes;
        /** The per-instance data of every instanced item, packed by each
         *  item's pipeline's instance layout; an item names its range with
         *  RenderItem::instance_offset and instance_count. */
        std::vector<std::byte> instance_data;

        /**
         * Resets the snapshot for reuse, keeping the vectors' backing storage so
         * rebuilding it next frame does not reallocate (§5).
         */
        void clear()
        {
            opaque_items.clear();
            transparent_items.clear();
            lights.clear();
            joint_matrices.clear();
            skin_palettes.clear();
            instance_data.clear();
            view_matrix = {};
            projection_matrix = {};
            camera_position = {};
            ambient_light = {};
            time = 0.0f;
        }
    };
} // Tungsten
