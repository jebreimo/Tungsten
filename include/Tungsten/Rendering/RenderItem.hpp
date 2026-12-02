//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-06-21.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <array>
#include <cstdint>
#include <Xyz/Matrix.hpp>

#include "../Resources/ResourceRefs.hpp"

namespace Tungsten
{
    constexpr size_t RENDER_ITEM_DATA_SIZE = (4 + 3) * 4;

    /** The skin palette of an item that is not skinned. */
    constexpr uint32_t NO_SKIN_PALETTE = UINT32_MAX;

    class RenderItem
    {
    public:
        [[nodiscard]] Xyz::Matrix4F world_transform() const;

        void set_world_transform(const Xyz::Matrix4F& transform);

        [[nodiscard]] Xyz::Matrix3F normal_matrix() const;

        void set_normal_matrix(const Xyz::Matrix3F& normal_matrix);

        [[nodiscard]]  MeshRef mesh() const;

        void set_mesh(MeshRef mesh);

        [[nodiscard]] MaterialRef material() const;

        void set_material(MaterialRef material);

        /**
         * The pipeline this item draws through. Carried on the item, rather
         * than looked up from the material at draw time, so a RenderItem is a
         * self-contained description of one draw.
         */
        [[nodiscard]] PipelineRef pipeline() const;

        void set_pipeline(PipelineRef pipeline);

        [[nodiscard]] uint64_t sort_key() const;

        void set_sort_key(uint64_t sort_key);

        /**
         * The index in RenderSnapshot::skin_palettes of the joint matrices
         * that deform this item, or NO_SKIN_PALETTE.
         */
        [[nodiscard]] uint32_t skin_palette() const;

        void set_skin_palette(uint32_t palette);

        /**
         * Where the item's instances start in RenderSnapshot::instance_data,
         * in bytes. Only read when the item's pipeline is instanced.
         */
        [[nodiscard]] uint32_t instance_offset() const;

        /**
         * The number of instances to draw. Only read when the item's
         * pipeline is instanced.
         */
        [[nodiscard]] uint32_t instance_count() const;

        void set_instances(uint32_t offset, uint32_t count);

        /**
         * Returns the item's std140 per-draw block — a column-major mat4 u_model
         * followed by a mat3 u_normal_matrix, whose three columns std140 pads
         * to vec4 each. 16 + 12 floats, ready to upload verbatim to the
         * per-draw UBO (binding 2). The size must keep matching the
         * PerDraw block the shaders declare.
         */
        [[nodiscard]]
        const std::array<float, RENDER_ITEM_DATA_SIZE>& data() const
        {
            return data_;
        }
    private:
        std::array<float, RENDER_ITEM_DATA_SIZE> data_ = {};
        MeshRef mesh_ = {};
        MaterialRef material_ = {};
        PipelineRef pipeline_ = {};
        uint64_t sort_key_ = 0;
        uint32_t skin_palette_ = NO_SKIN_PALETTE;
        uint32_t instance_offset_ = 0;
        uint32_t instance_count_ = 0;
    };
} // Tungsten
