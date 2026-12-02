//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-02.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Rendering/SpriteSystem.hpp"

#include <cstddef>
#include "Tungsten/Rendering/SnapshotBuilder.hpp"
#include "Tungsten/Resources/BuiltinShaders.hpp"
#include "Tungsten/Resources/Material.hpp"
#include "Tungsten/Resources/Mesh.hpp"
#include "Tungsten/Resources/ResourceManager.hpp"
#include "Tungsten/Resources/Shaders/BuiltinShaderSources.hpp"
#include "Tungsten/Resources/VertexLayoutBuilder.hpp"

namespace Tungsten
{
    namespace
    {
        constexpr uint32_t VERTEX_COUNT = 4;
        constexpr uint32_t INDEX_COUNT = 6;

        // The instance layout below reads SpriteInstance's fields at these
        // offsets.
        static_assert(sizeof(SpriteInstance) == 56);
        static_assert(offsetof(SpriteInstance, rotation) == 12);
        static_assert(offsetof(SpriteInstance, size) == 16);
        static_assert(offsetof(SpriteInstance, color) == 24);
        static_assert(offsetof(SpriteInstance, tex_rect) == 40);

        void register_shader_family(ResourceManager& resources)
        {
            ShaderFamily family;
            family.vertex_source = SPRITE_VERTEX;
            family.fragment_source = SPRITE_FRAGMENT;
            family.samplers = {{"u_texture", TextureContent::COLOR}};
            family.required_attributes =
                semantic_bit(AttributeSemantic::POSITION)
                | semantic_bit(AttributeSemantic::INSTANCE_0)
                | semantic_bit(AttributeSemantic::INSTANCE_1)
                | semantic_bit(AttributeSemantic::INSTANCE_2)
                | semantic_bit(AttributeSemantic::INSTANCE_3);
            resources.register_shader_family(SPRITE_FAMILY, std::move(family));
        }

        VertexLayoutRef quad_layout(ResourceManager& resources)
        {
            return resources.register_layout(
                VertexLayoutBuilder()
                .add_attribute(AttributeSemantic::POSITION)
                .set_component_count(2)
                .build());
        }

        VertexLayoutRef instance_layout(ResourceManager& resources)
        {
            return resources.register_layout(
                VertexLayoutBuilder()
                .add_attribute(AttributeSemantic::INSTANCE_0)
                .set_component_count(4)
                .add_attribute(AttributeSemantic::INSTANCE_1)
                .set_component_count(2)
                .add_attribute(AttributeSemantic::INSTANCE_2)
                .set_component_count(4)
                .add_attribute(AttributeSemantic::INSTANCE_3)
                .set_component_count(4)
                .build());
        }

        MeshRef make_quad_mesh(ResourceManager& resources,
                               BufferArenaRef vbo_arena,
                               BufferArenaRef ebo_arena)
        {
            constexpr float vertexes[2 * VERTEX_COUNT] = {
                -0.5f, -0.5f,
                0.5f, -0.5f,
                0.5f, 0.5f,
                -0.5f, 0.5f
            };
            uint16_t indexes[INDEX_COUNT] = {
                0, 1, 2,
                0, 2, 3
            };

            const auto vertices = resources.allocate(vbo_arena, VERTEX_COUNT);
            const auto indices = resources.allocate(ebo_arena, INDEX_COUNT);

            // Rebase to absolute indices: the portable path has no
            // baseVertex draw argument.
            for (auto& index : indexes)
                index = uint16_t(index + vertices.offset);

            resources.upload(vertices, vertexes, sizeof(vertexes));
            resources.upload(indices, indexes, sizeof(indexes));

            Mesh mesh;
            mesh.streams = {vertices};
            mesh.layout = quad_layout(resources);
            mesh.ebo = indices;
            return resources.create_mesh(std::move(mesh));
        }

        PipelineDescriptor make_descriptor(ResourceManager& resources,
                                           SpriteBlend blend)
        {
            // No culling, so a sprite can be mirrored with a negative size.
            PipelineDescriptor descriptor;
            descriptor.shader = resources.register_shader_variant(
                {SPRITE_FAMILY, 0});
            descriptor.layout = quad_layout(resources);
            descriptor.instance_layout = instance_layout(resources);
            descriptor.instance_stride = sizeof(SpriteInstance);
            descriptor.queue = RenderQueue::TRANSPARENT;
            descriptor.depth.write = false;
            descriptor.raster.cull_enabled = false;
            descriptor.blend.enabled = true;
            descriptor.blend.src_color = BlendFunction::SRC_ALPHA;
            if (blend == SpriteBlend::ADDITIVE)
            {
                // The target's alpha is left as it is.
                descriptor.blend.dst_color = BlendFunction::ONE;
                descriptor.blend.src_alpha = BlendFunction::ZERO;
                descriptor.blend.dst_alpha = BlendFunction::ONE;
            }
            else
            {
                descriptor.blend.dst_color = BlendFunction::ONE_MINUS_SRC_ALPHA;
                descriptor.blend.src_alpha = BlendFunction::ONE;
                descriptor.blend.dst_alpha = BlendFunction::ONE_MINUS_SRC_ALPHA;
            }
            return descriptor;
        }
    }

    SpriteSystem::SpriteSystem(ResourceManager& resources)
        : resources_(resources)
    {
        register_shader_family(resources);

        vbo_arena_ = resources.create_arena(
            BufferUsage::STATIC_DRAW, 2 * sizeof(float), VERTEX_COUNT);
        ebo_arena_ = resources.create_arena(
            BufferUsage::STATIC_DRAW, sizeof(uint16_t), INDEX_COUNT);
        quad_mesh_ = make_quad_mesh(resources, vbo_arena_, ebo_arena_);
    }

    SpriteSystem::~SpriteSystem()
    {
        for (const auto material : materials_)
            resources_.destroy_material(material);
        resources_.destroy_mesh(quad_mesh_);
        resources_.destroy_arena(vbo_arena_);
        resources_.destroy_arena(ebo_arena_);
    }

    MaterialRef SpriteSystem::create_material(TextureRef texture,
                                              SpriteBlend blend)
    {
        Material material;
        material.pipeline = resources_.register_pipeline(
            make_descriptor(resources_, blend));
        if (texture)
            material.textures = {texture};
        const auto ref = resources_.create_material(std::move(material));
        materials_.push_back(ref);
        return ref;
    }

    void SpriteSystem::add_sprites(SnapshotBuilder& builder,
                                   RenderSnapshot& out,
                                   MaterialRef material,
                                   std::span<const SpriteInstance> sprites,
                                   uint32_t render_layer,
                                   const Xyz::Matrix4F& world_transform) const
    {
        builder.add_instanced({
            .mesh = quad_mesh_,
            .material = material,
            .instances = std::as_bytes(sprites),
            .instance_count = uint32_t(sprites.size()),
            .world_transform = world_transform,
            .render_layer = render_layer
        }, out);
    }
} // Tungsten
