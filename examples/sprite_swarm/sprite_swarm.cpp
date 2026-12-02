//****************************************************************************
// Copyright © 2026 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2026-12-02.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************

// Tungsten's SpriteSystem: thousands of moving sprites, drawn with one
// instanced draw call per batch. Glowing dots are drawn with additive
// blending and a generated texture, spinning bars with ordinary alpha
// blending and no texture. The window title shows the frame rate.
//
// Controls: up and down arrows double or halve the number of sprites.

#include <cmath>
#include <format>
#include <iostream>
#include <random>
#include <vector>

#include "Tungsten/Tungsten.hpp"

namespace
{
    using namespace Tungsten;

    constexpr float HALF_HEIGHT = 10;
    constexpr size_t INITIAL_COUNT = 10000;
    constexpr size_t MAX_COUNT = 1 << 20;
    constexpr int GLOW_SIZE = 64;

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
                const auto alpha = std::pow(1 - r, 2.0f);
                auto* p = &pixels[size_t(y * GLOW_SIZE + x) * 4];
                p[0] = p[1] = p[2] = 255;
                p[3] = uint8_t(std::lround(alpha * 255));
            }
        }
        return resources.create_texture(TextureImage2D{
            .size = {GLOW_SIZE, GLOW_SIZE},
            .format = RGBA_TEXTURE,
            .pixels = pixels.data()
        });
    }

    class SpriteSwarm : public EventLoop
    {
    public:
        explicit SpriteSwarm(SdlApplication& app)
            : EventLoop(app),
              sprites_(resources_),
              renderer_(resources_)
        {
            glow_texture_ = make_glow_texture(resources_);
            glow_material_ = sprites_.create_material(glow_texture_,
                                                      SpriteBlend::ADDITIVE);
            bar_material_ = sprites_.create_material();

            camera_ = scene_.add_node();
            camera_.set_local_transform({.translation = {0, 0, 10}});
            camera_.add(CameraComponent{
                .mode = ProjectionMode::ORTHOGRAPHIC,
                .near_plane = 1,
                .far_plane = 20,
                .ortho_size = HALF_HEIGHT,
                .aspect = app.viewport().aspect_ratio()
            });

            resize(INITIAL_COUNT);
            set_swap_interval(app, SwapInterval::VSYNC);
        }

        ~SpriteSwarm() override
        {
            resources_.destroy_texture(glow_texture_);
        }

        bool on_event(const SDL_Event& event) override
        {
            if (event.type != SDL_EVENT_KEY_DOWN)
                return false;

            switch (event.key.scancode)
            {
            case SDL_SCANCODE_UP:
                resize(std::min(movers_.size() * 2, MAX_COUNT));
                return true;
            case SDL_SCANCODE_DOWN:
                resize(std::max<size_t>(movers_.size() / 2, 1));
                return true;
            default:
                return false;
            }
        }

        void on_update() override
        {
            const auto now = SDL_GetTicksNS();
            const auto dt = std::min(float(now - last_ticks_) * 1e-9f, 0.1f);
            last_ticks_ = now;

            const auto half_width = HALF_HEIGHT * aspect_;
            for (auto& m : movers_)
            {
                auto& p = m.sprite.position;
                p[0] += m.velocity[0] * dt;
                p[1] += m.velocity[1] * dt;
                if (std::abs(p[0]) > half_width)
                    m.velocity[0] = std::copysign(m.velocity[0], -p[0]);
                if (std::abs(p[1]) > HALF_HEIGHT)
                    m.velocity[1] = std::copysign(m.velocity[1], -p[1]);
                m.sprite.rotation += m.spin * dt;
            }

            count_frame(now);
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

            // The movers alternate between dots and bars.
            dots_.clear();
            bars_.clear();
            for (size_t i = 0; i < movers_.size(); ++i)
                (i % 4 == 0 ? bars_ : dots_).push_back(movers_[i].sprite);

            // The bars go in a lower layer, so the glow is drawn over them.
            sprites_.add_sprites(builder_, snapshot, bar_material_, bars_, 0);
            sprites_.add_sprites(builder_, snapshot, glow_material_, dots_, 1);
            snapshots_.swap();

            renderer_.render(snapshots_.front(), {
                .viewport = viewport,
                .color = {.clear_color = {0.02f, 0.02f, 0.05f, 1.0f}}
            });

            resources_.collect_garbage(frame_);
            ++frame_;
            redraw();
        }

    private:
        struct Mover
        {
            SpriteInstance sprite;
            Xyz::Vector2F velocity;
            float spin = 0;
        };

        void resize(size_t count)
        {
            std::uniform_real_distribution<float> unit(-1, 1);
            std::uniform_real_distribution<float> hue(0, 1);
            const auto half_width = HALF_HEIGHT * aspect_;
            while (movers_.size() < count)
            {
                const bool bar = movers_.size() % 4 == 0;
                const auto h = hue(random_);
                Mover m;
                m.sprite.position = {unit(random_) * half_width,
                                     unit(random_) * HALF_HEIGHT, 0};
                m.sprite.size = bar ? Xyz::Vector2F{0.08f, 0.6f}
                                    : Xyz::Vector2F{0.5f, 0.5f};
                m.sprite.color = {0.5f + 0.5f * std::cos(6.283f * h),
                                  0.5f + 0.5f * std::cos(6.283f * (h + 0.33f)),
                                  0.5f + 0.5f * std::cos(6.283f * (h + 0.67f)),
                                  bar ? 0.8f : 1.0f};
                m.velocity = {unit(random_) * 4, unit(random_) * 4};
                m.spin = bar ? unit(random_) * 6 : 0;
                movers_.push_back(m);
            }
            movers_.resize(count);
        }

        void count_frame(uint64_t now)
        {
            ++frames_counted_;
            const auto elapsed = now - count_start_;
            if (elapsed < 1'000'000'000)
                return;

            const auto fps = double(frames_counted_) * 1e9 / double(elapsed);
            const auto title = std::format("Sprite swarm: {} sprites, {:.0f} fps",
                                           movers_.size(), fps);
            SDL_SetWindowTitle(application().window(), title.c_str());
            frames_counted_ = 0;
            count_start_ = now;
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
        MaterialRef bar_material_;

        std::vector<Mover> movers_;
        std::vector<SpriteInstance> dots_;
        std::vector<SpriteInstance> bars_;
        std::mt19937 random_{1234};
        float aspect_ = 1;
        uint64_t last_ticks_ = SDL_GetTicksNS();
        uint64_t count_start_ = last_ticks_;
        uint64_t frames_counted_ = 0;
        uint64_t frame_ = 0;
    };
}

int main(int argc, char* argv[])
{
    try
    {
        SdlApplication app("Sprite swarm");
        app.parse_command_line_options(argc, argv);
        app.run<SpriteSwarm>();
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
