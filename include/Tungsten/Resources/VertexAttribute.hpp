//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-06-29.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <cstdint>
#include "Tungsten/Gpu/GpuTypes.hpp"

namespace Tungsten
{
    /**
     * The semantic role a vertex attribute plays, independent of the shader
     * location it ends up bound to. A VertexLayout pairs each semantic with a
     * location when it resolves against a ShaderProgram, so meshes describe
     * *what* an attribute is (a position, a normal, ...) rather than hard-coding
     * *where* it goes. The indexed members (TEX_COORD_0/_1, COLOR_0) follow the
     * glTF multi-channel convention.
     *
     * INSTANCE_0 to INSTANCE_3 are per-instance attributes with no fixed
     * meaning: they appear only in a PipelineDescriptor's instance_layout,
     * and each shader family that reads them says what they hold.
     */
    enum class AttributeSemantic : uint8_t
    {
        POSITION,
        NORMAL,
        TANGENT,
        BITANGENT,
        TEX_COORD_0,
        TEX_COORD_1,
        COLOR_0,
        BONE_INDICES,
        BONE_WEIGHTS,
        INSTANCE_0,
        INSTANCE_1,
        INSTANCE_2,
        INSTANCE_3
    };

    /**
     * One attribute within a VertexLayout: which semantic it carries, which
     * vertex stream (buffer binding) it is read from, and how to interpret the
     * bytes at offset_in_stream within that stream's vertex.
     */
    struct VertexAttribute
    {
        AttributeSemantic semantic = AttributeSemantic::POSITION;
        uint8_t stream_index = 0;
        VertexAttributeDataType data_type = VertexAttributeDataType::FLOAT;
        uint8_t component_count = 0;
        bool normalized = false;
        uint16_t offset_in_stream = 0;

        bool operator==(const VertexAttribute&) const = default;
    };

    /**
     * A set of AttributeSemantics, one bit per enumerator.
     */
    using AttributeSemanticMask = uint16_t;

    constexpr AttributeSemanticMask semantic_bit(AttributeSemantic semantic)
    {
        return AttributeSemanticMask(1u << uint32_t(semantic));
    }

    /**
     * The size of one component of a vertex attribute, in bytes.
     */
    constexpr uint32_t byte_size(VertexAttributeDataType type)
    {
        switch (type)
        {
        case VertexAttributeDataType::INT32:
        case VertexAttributeDataType::UINT32:
        case VertexAttributeDataType::FLOAT:
            return 4;
        case VertexAttributeDataType::NONE:
            break;
        }
        return 0;
    }

    /**
     * How many bytes of a vertex this attribute occupies, which is what its
     * offset within a stream has to leave room for.
     */
    constexpr uint32_t byte_size(const VertexAttribute& attribute)
    {
        return byte_size(attribute.data_type) * attribute.component_count;
    }

    /**
     * Returns the fixed vertex-attribute location a semantic is bound to, shared by every
     * shader and every VAO. Because a cached VAO is reused across all
     * shaders that draw a given layout, locations cannot be per-shader; the
     * AttributeSemantic enum order *is* the location table (POSITION = 0,
     * NORMAL = 1, ...). This is the vertex-attribute analogue of the fixed UBO
     * binding points: every shader declares `layout(location = N) in ...` to
     * match, and the renderer never remaps.
     */
    inline uint32_t attribute_location(AttributeSemantic semantic)
    {
        return static_cast<uint32_t>(semantic);
    }
} // Tungsten
