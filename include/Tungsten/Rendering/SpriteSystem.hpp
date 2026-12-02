//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-02.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <span>
#include <vector>
#include <Xyz/Matrix.hpp>
#include <Xyz/Vector.hpp>
#include "../Resources/ResourceRefs.hpp"

namespace Tungsten
{
    class ResourceManager;
    class SnapshotBuilder;
    struct RenderSnapshot;

    /**
     * One sprite: a rectangle in the xy plane of its draw's model space.
     * The layout is the instance layout of the sprite pipelines, so an
     * array of these is uploaded as is.
     */
    struct SpriteInstance
    {
        /** The centre of the sprite. */
        Xyz::Vector3F position;
        /** The rotation about the z axis, counter-clockwise, in radians. */
        float rotation = 0;
        /** The full width and height. */
        Xyz::Vector2F size = {1, 1};
        /**
         * Multiplied with the texture. sRGB, like every colour a caller
         * authors, with straight alpha.
         */
        Xyz::Vector4F color = {1, 1, 1, 1};
        /**
         * The part of the texture the sprite shows, as (u0, v0, u1, v1).
         * (u0, v0) is at the sprite's lower left corner.
         */
        Xyz::Vector4F tex_rect = {0, 0, 1, 1};
    };

    /** How sprites are combined with what is behind them. */
    enum class SpriteBlend
    {
        /** Ordinary transparency, with straight alpha. */
        ALPHA,
        /**
         * Adds the colour, scaled by alpha. For glows, sparks and lasers;
         * the result doesn't depend on the drawing order.
         */
        ADDITIVE
    };

    /**
     * Draws large numbers of unlit, optionally textured sprites, one
     * instanced draw call per batch.
     *
     * Sprites don't live in the scene graph. Each frame, after
     * SnapshotBuilder::build, add every batch to the snapshot with
     * add_sprites. Sprites are drawn in the transparent queue, depth-tested
     * against the scene but not writing depth; use render layers to order
     * batches.
     *
     * Owns the quad mesh and the materials it creates, so it must outlive
     * every snapshot that refers to them. The constructor creates GL
     * objects, so a context must be current.
     */
    class SpriteSystem
    {
    public:
        /** Registers the sprite shader family and creates the quad mesh. */
        explicit SpriteSystem(ResourceManager& resources);

        ~SpriteSystem();

        SpriteSystem(const SpriteSystem&) = delete;

        SpriteSystem& operator=(const SpriteSystem&) = delete;

        /**
         * Creates a material that draws sprites with @a texture, or plain
         * colour if it is null. The texture's content must be COLOR. The
         * material is destroyed with the sprite system.
         */
        MaterialRef create_material(TextureRef texture = {},
                                    SpriteBlend blend = SpriteBlend::ALPHA);

        /**
         * Appends @a sprites to @a out as one instanced draw, using a
         * material from create_material. @a world_transform applies to
         * every sprite.
         */
        void add_sprites(SnapshotBuilder& builder,
                         RenderSnapshot& out,
                         MaterialRef material,
                         std::span<const SpriteInstance> sprites,
                         uint32_t render_layer = 0,
                         const Xyz::Matrix4F& world_transform
                             = Xyz::Matrix4F::identity()) const;

    private:
        ResourceManager& resources_;
        BufferArenaRef vbo_arena_ = {};
        BufferArenaRef ebo_arena_ = {};
        MeshRef quad_mesh_ = {};
        std::vector<MaterialRef> materials_;
    };
} // Tungsten
