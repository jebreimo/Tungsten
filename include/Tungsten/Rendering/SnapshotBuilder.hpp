//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-07-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once
#include <cstddef>
#include <memory>
#include <span>
#include "../SceneGraph/NodeId.hpp"
#include "RenderSnapshot.hpp"

namespace Tungsten
{
    class ResourceManager;
    class Scene;

    /**
     * A mesh drawn many times in one draw call, each instance with its own
     * attributes. See SnapshotBuilder::add_instanced.
     */
    struct InstancedDraw
    {
        MeshRef mesh;
        /** The material's pipeline must be instanced. */
        MaterialRef material;
        /** Packed according to the pipeline's instance layout and stride. */
        std::span<const std::byte> instances;
        uint32_t instance_count = 0;
        /** Applied to every instance, as u_model. */
        Xyz::Matrix4F world_transform = Xyz::Matrix4F::identity();
        uint32_t render_layer = 0;
    };

    /**
     * Extracts an immutable RenderSnapshot from the mutable scene graph — the
     * bridge between the two sides. Call Scene::resolve_transforms first so
     * extraction reads finalized world matrices.
     *
     * Extraction is three flat passes over the scene's renderable array rather
     * than a walk of the hierarchy: world-space bounds into struct-of-arrays
     * scratch, then a frustum test over those arrays, then RenderItems for
     * whatever survived. Splitting it that way is what makes the middle pass —
     * the one that touches every object every frame — a branch-free loop over
     * six float arrays that a compiler can vectorize.
     *
     * The builder resolves MaterialRefs through the ResourceManager to reach
     * the shader ref and transparency for the sort key.
     */
    class SnapshotBuilder
    {
    public:
        explicit SnapshotBuilder(ResourceManager& resources);

        ~SnapshotBuilder();

        /**
         * The builder holds a ref into one ResourceManager, so it is neither
         * copied nor moved.
         */
        SnapshotBuilder(const SnapshotBuilder&) = delete;
        SnapshotBuilder& operator=(const SnapshotBuilder&) = delete;

        /**
         * Fills `out` (typically the scene's back buffer) with what the camera
         * on `camera_node` sees. `out` is cleared first; its storage is reused.
         * The scene-level fields the builder cannot know — time,
         * ambient_light — are left at their defaults for the caller to fill
         * in. Throws if camera_node has no CameraComponent.
         */
        void build(const Scene& scene, NodeId camera_node, RenderSnapshot& out);

        /**
         * Appends an instanced draw to `out`, which must have been filled by
         * build() first. The instances are copied into out.instance_data.
         *
         * The draw is sorted like a renderable at the transform's origin, so
         * use the render layer to order it relative to the scene's other
         * items. Throws if the material's pipeline is not instanced, or if
         * the size of `draw.instances` doesn't match the instance count.
         */
        void add_instanced(const InstancedDraw& draw, RenderSnapshot& out);

    private:
        struct Members;
        std::unique_ptr<Members> members_;
    };
} // Tungsten
