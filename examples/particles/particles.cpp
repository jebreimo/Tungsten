//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-03.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************

// Tungsten's ParticleSystem: fireworks. Every few tenths of a second a
// rocket bursts at a random spot into stretched, falling sparks around a
// short flash. All particles are drawn as one additive sprite batch.

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

#include "Tungsten/Tungsten.hpp"

namespace
{
    using namespace Tungsten;

    constexpr float HALF_HEIGHT = 10;
    constexpr float BURST_INTERVAL = 0.3f;
    constexpr int GLOW_SIZE = 64;

    // The colours of the sparks, in sRGB; one particle type for each.
    constexpr Xyz::Vector4F HUES[] = {
        {1, 0.35f, 0.3f, 1},
        {1, 0.8f, 0.3f, 1},
        {0.4f, 1, 0.45f, 1},
        {0.35f, 0.7f, 1, 1},
        {0.85f, 0.45f, 1, 1}
    };
    constexpr uint16_t FLASH_TYPE = std::size(HUES);

    // A white dot that fades to transparent at the edge.
    TextureRef make_glow_texture(ResourceManager& resources)
    {
        std::vector<uint8_t> pixels(GLOW_SIZE * GLOW_SIZE * 4);
        for (int y = 0; y < GLOW_SIZE; ++y)
        {
            for (int x = 0; x < GLOW_SIZE; ++x)
            {
                const auto dx = (float(x) + 0.5f) / GLOW_SIZE * 2 - 1;
                const auto dy = (float(y) + 0.5f) / GLOW_SIZE * 2 - 1;
                const auto r = std::min(std::sqrt(dx * dx + dy * dy), 1.0f);
                auto* p = &pixels[size_t(y * GLOW_SIZE + x) * 4];
                p[0] = p[1] = p[2] = 255;
                p[3] = uint8_t(std::lround(std::pow(1 - r, 1.5f) * 255));
            }
        }
        return resources.create_texture(TextureImage2D{
            .size = {GLOW_SIZE, GLOW_SIZE},
            .format = RGBA_TEXTURE,
            .pixels = pixels.data()
        });
    }

    std::vector<ParticleType> make_particle_types()
    {
        std::vector<ParticleType> types;
        for (const auto& hue : HUES)
        {
            types.push_back({
                .count = 120,
                .min_speed = 1,
                .max_speed = 7,
                .min_lifetime = 0.8f,
                .max_lifetime = 1.6f,
                .start_size = 0.25f,
                .end_size = 0.1f,
                .stretch = 0.06f,
                .start_color = hue,
                .end_color = {hue[0], hue[1], hue[2], 0},
                .drag = 1.5f,
                .acceleration = {0, -3}
            });
        }
        // FLASH_TYPE: one big glow that swells and fades quickly.
        types.push_back({
            .count = 1,
            .min_speed = 0,
            .max_speed = 0,
            .min_lifetime = 0.25f,
            .max_lifetime = 0.25f,
            .start_size = 2,
            .end_size = 5,
            .start_color = {1, 0.95f, 0.85f, 0.9f},
            .end_color = {1, 0.95f, 0.85f, 0}
        });
        return types;
    }

    class Fireworks : public EventLoop
    {
    public:
        explicit Fireworks(SdlApplication& app)
            : EventLoop(app),
              sprites_(resources_),
              renderer_(resources_)
        {
            glow_texture_ = make_glow_texture(resources_);
            glow_material_ = sprites_.create_material(glow_texture_,
                                                      SpriteBlend::ADDITIVE);

            camera_ = scene_.add_node();
            camera_.set_local_transform({.translation = {0, 0, 10}});
            camera_.add(CameraComponent{
                .mode = ProjectionMode::ORTHOGRAPHIC,
                .near_plane = 1,
                .far_plane = 20,
                .ortho_size = HALF_HEIGHT,
                .aspect = app.viewport().aspect_ratio()
            });

            set_swap_interval(app, SwapInterval::VSYNC);
        }

        ~Fireworks() override
        {
            resources_.destroy_texture(glow_texture_);
        }

        void on_update() override
        {
            const auto now = SDL_GetTicksNS();
            const auto dt = std::min(float(now - last_ticks_) * 1e-9f, 0.1f);
            last_ticks_ = now;

            until_burst_ -= dt;
            while (until_burst_ <= 0)
            {
                launch();
                until_burst_ += BURST_INTERVAL;
            }
            particles_.update(dt);
        }

        void on_draw() override
        {
            const auto viewport = application().viewport();
            aspect_ = viewport.aspect_ratio();
            camera_.get<CameraComponent>().aspect = aspect_;

            resources_.begin_frame(frame_);

            scene_.resolve_transforms();
            auto& snapshot = snapshots_.back();
            builder_.build(scene_, camera_.id(), snapshot);

            sprite_buffer_.clear();
            particles_.append_sprites(sprite_buffer_);
            sprites_.add_sprites(builder_, snapshot, glow_material_,
                                 sprite_buffer_);
            snapshots_.swap();

            renderer_.render(snapshots_.front(), {
                .viewport = viewport,
                .color = {.clear_color = {0.01f, 0.01f, 0.03f, 1.0f}}
            });

            resources_.collect_garbage(frame_);
            ++frame_;
            redraw();
        }

    private:
        void launch()
        {
            std::uniform_real_distribution<float> unit(-0.8f, 0.8f);
            std::uniform_int_distribution<int> hue(0, int(std::size(HUES)) - 1);
            const Xyz::Vector3F position{unit(random_) * HALF_HEIGHT * aspect_,
                                         unit(random_) * HALF_HEIGHT, 0};
            particles_.burst(uint16_t(hue(random_)), position);
            particles_.burst(FLASH_TYPE, position);
        }

        ResourceManager resources_;
        SpriteSystem sprites_;
        Scene scene_;
        DoubleBuffer<RenderSnapshot> snapshots_;
        SnapshotBuilder builder_{resources_};
        Renderer renderer_;
        NodeHandle camera_;
        TextureRef glow_texture_;
        MaterialRef glow_material_;

        ParticleSystem particles_{make_particle_types(), 8192};
        std::vector<SpriteInstance> sprite_buffer_;
        std::mt19937 random_{1234};
        float aspect_ = 1;
        float until_burst_ = 0;
        uint64_t last_ticks_ = SDL_GetTicksNS();
        uint64_t frame_ = 0;
    };
}

int main(int argc, char* argv[])
{
    try
    {
        SdlApplication app("Particles");
        app.parse_command_line_options(argc, argv);
        app.run<Fireworks>();
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
