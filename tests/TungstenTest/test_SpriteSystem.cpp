//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-02.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#include "Tungsten/Rendering/SpriteSystem.hpp"

#include <cstring>
#include <catch2/catch_test_macros.hpp>
#include "Tungsten/Gl/DummyOglWrapper.hpp"
#include "Tungsten/Rendering/SnapshotBuilder.hpp"
#include "Tungsten/Resources/BuiltinShaders.hpp"
#include "Tungsten/Resources/Material.hpp"
#include "Tungsten/Resources/ResourceManager.hpp"
#include "Tungsten/Resources/VertexLayoutBuilder.hpp"
#include "Tungsten/SceneGraph/CameraComponent.hpp"
#include "Tungsten/SceneGraph/NodeHandle.hpp"
#include "Tungsten/SceneGraph/Scene.hpp"
#include "Tungsten/TungstenException.hpp"

using namespace Tungsten;

namespace
{
    // Fabricates GL ids and reports every shader as compiled and linked, so
    // that sprite materials can be created without a GL context.
    class FakeOglWrapper : public DummyOglWrapper
    {
    public:
        void gen_buffers(GLsizei n, GLuint* buffers) override
        {
            for (GLsizei i = 0; i < n; ++i)
                buffers[i] = next_id_++;
        }

        void gen_vertex_arrays(GLsizei n, GLuint* arrays) override
        {
            for (GLsizei i = 0; i < n; ++i)
                arrays[i] = next_id_++;
        }

        GLuint create_shader(GLenum) override
        {
            return next_id_++;
        }

        GLuint create_program() override
        {
            return next_id_++;
        }

        // ShaderPreprocessor derives its #version from these.
        const GLubyte* get_string(GLenum name) override
        {
            if (name == 0x8B8C) // GL_SHADING_LANGUAGE_VERSION
                return reinterpret_cast<const GLubyte*>("3.00");
            if (name == 0x1F02) // GL_VERSION
                return reinterpret_cast<const GLubyte*>("OpenGL ES 3.0");
            return nullptr;
        }

        void get_shader(GLuint, GLenum, GLint* param) override
        {
            *param = 1; // compiled
        }

        void get_program(GLuint, GLenum, GLint* param) override
        {
            *param = 1; // linked
        }

        GLuint get_uniform_block_index(GLuint, const GLchar* name) override
        {
            if (std::strcmp(name, "PerFrame") == 0)
                return 10;
            if (std::strcmp(name, "PerDraw") == 0)
                return 12;
            return 0xFFFFFFFFu;
        }

    private:
        GLuint next_id_ = 1;
    };

    struct FakeGlSession
    {
        FakeGlSession()
        {
            previous_ = set_custom_ogl_wrapper(
                std::make_unique<FakeOglWrapper>());
        }

        ~FakeGlSession()
        {
            set_custom_ogl_wrapper(std::move(previous_));
        }

    private:
        std::unique_ptr<IOglWrapper> previous_;
    };

    // A sprite system and a snapshot built from a scene with nothing but
    // an orthographic camera.
    struct Bench
    {
        Bench()
        {
            auto camera = scene.add_node();
            camera.set_local_transform({.translation = {0, 0, 10}});
            camera.add(CameraComponent{
                .mode = ProjectionMode::ORTHOGRAPHIC,
                .near_plane = 1,
                .far_plane = 20,
                .ortho_size = 5
            });
            scene.resolve_transforms();
            builder.build(scene, camera.id(), snapshot);
        }

        FakeGlSession gl;
        ResourceManager resources;
        SpriteSystem sprites{resources};
        Scene scene;
        SnapshotBuilder builder{resources};
        RenderSnapshot snapshot;
    };

    SpriteInstance make_sprite(float x)
    {
        return {.position = {x, 0, 0}};
    }
}

TEST_CASE("SpriteSystem: a batch becomes one transparent instanced item")
{
    Bench bench;
    const auto material = bench.sprites.create_material();
    const SpriteInstance sprites[] = {make_sprite(1), make_sprite(2),
                                      make_sprite(3)};

    bench.sprites.add_sprites(bench.builder, bench.snapshot, material,
                              sprites);

    const auto& snapshot = bench.snapshot;
    REQUIRE(snapshot.opaque_items.empty());
    REQUIRE(snapshot.transparent_items.size() == 1);
    const auto& item = snapshot.transparent_items[0];
    REQUIRE(item.material() == material);
    REQUIRE(item.instance_offset() == 0);
    REQUIRE(item.instance_count() == 3);
    REQUIRE(snapshot.instance_data.size() == sizeof(sprites));
    REQUIRE(std::memcmp(snapshot.instance_data.data(), sprites,
                        sizeof(sprites)) == 0);

    const auto& pipeline = bench.resources.get_pipeline(item.pipeline());
    REQUIRE(pipeline.instance_layout);
    REQUIRE(pipeline.instance_stride == sizeof(SpriteInstance));
}

TEST_CASE("SpriteSystem: each batch starts on a 16-byte boundary")
{
    Bench bench;
    const auto material = bench.sprites.create_material();
    const SpriteInstance first[] = {make_sprite(1)};
    const SpriteInstance second[] = {make_sprite(2), make_sprite(3)};

    bench.sprites.add_sprites(bench.builder, bench.snapshot, material, first);
    bench.sprites.add_sprites(bench.builder, bench.snapshot, material, second);

    const auto& items = bench.snapshot.transparent_items;
    REQUIRE(items.size() == 2);
    REQUIRE(items[1].instance_offset() == 64);
    REQUIRE(items[1].instance_count() == 2);
    REQUIRE(bench.snapshot.instance_data.size() == 64 + sizeof(second));
    REQUIRE(std::memcmp(bench.snapshot.instance_data.data() + 64, second,
                        sizeof(second)) == 0);
}

TEST_CASE("SpriteSystem: an empty batch adds nothing")
{
    Bench bench;
    const auto material = bench.sprites.create_material();
    bench.sprites.add_sprites(bench.builder, bench.snapshot, material, {});
    REQUIRE(bench.snapshot.transparent_items.empty());
    REQUIRE(bench.snapshot.instance_data.empty());
}

TEST_CASE("SpriteSystem: a higher render layer is drawn later")
{
    Bench bench;
    const auto material = bench.sprites.create_material(
        {}, SpriteBlend::ADDITIVE);
    const SpriteInstance sprites[] = {make_sprite(0)};

    bench.sprites.add_sprites(bench.builder, bench.snapshot, material,
                              sprites, 1);
    bench.sprites.add_sprites(bench.builder, bench.snapshot, material,
                              sprites, 0);

    const auto& items = bench.snapshot.transparent_items;
    REQUIRE(items[0].sort_key() > items[1].sort_key());
}

TEST_CASE("SnapshotBuilder: instance data must match the instance count")
{
    Bench bench;
    const auto material = bench.sprites.create_material();
    const SpriteInstance sprites[] = {make_sprite(0)};

    InstancedDraw draw{
        .material = material,
        .instances = std::as_bytes(std::span(sprites)),
        .instance_count = 2
    };
    REQUIRE_THROWS_AS(bench.builder.add_instanced(draw, bench.snapshot),
                      TungstenException);
}

TEST_CASE("ResourceManager: an instanced shader needs its instance layout")
{
    Bench bench;
    auto& resources = bench.resources;

    PipelineDescriptor descriptor;
    descriptor.shader = resources.register_shader_variant({SPRITE_FAMILY, 0});
    descriptor.layout = resources.register_layout(
        VertexLayoutBuilder()
        .add_attribute(AttributeSemantic::POSITION)
        .set_component_count(2)
        .build());
    REQUIRE_THROWS_AS(resources.register_pipeline(descriptor),
                      TungstenException);
}

TEST_CASE("ResourceManager: instance attributes must fit in the stride")
{
    Bench bench;
    auto& resources = bench.resources;
    const auto material = bench.sprites.create_material();

    auto descriptor = resources.get_pipeline(
        resources.get_material(material).pipeline);
    descriptor.instance_stride = sizeof(SpriteInstance) - 4;
    REQUIRE_THROWS_AS(resources.register_pipeline(descriptor),
                      TungstenException);
}
