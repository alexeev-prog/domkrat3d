#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>

#include "domkrat3d/engine/application.hpp"
#include "domkrat3d/render/screenshot.hpp"
#include "domkrat3d/render/vulkan_renderer.hpp"

namespace dk {

Application::Application(AppConfig config, Logger& logger)
    : config_(std::move(config))
    , logger_(logger) {}

auto Application::run(Game& game) -> int {
    if (config_.headless) {
        return run_headless(game);
    }
    return run_windowed(game);
}

auto Application::run_windowed(Game& game) -> int {
    std::unique_ptr<IWindow> window;
    std::unique_ptr<VulkanRenderer> renderer;
    try {
        window = create_glfw_window(config_.window, logger_);
        game.on_start();
        renderer = std::make_unique<VulkanRenderer>(window->native_handle(), logger_);
        RendererConfig renderer_config{};
        renderer_config.width = window->framebuffer_width();
        renderer_config.height = window->framebuffer_height();
        renderer_config.vsync = true;
        renderer_config.validation = config_.validation;
        renderer_config.headless = false;
        renderer->initialize(renderer_config, game.mesh_library());

        Frame frame;
        frame.post = config_.post;
        auto previous = std::chrono::steady_clock::now();
        f32 elapsed = 0.0F;
        u64 frame_index = 0;

        while (!window->should_close()) {
            window->poll_events();
            InputState& input = window->input();
            if (input.was_pressed(Key::Escape)) {
                window->request_close();
                break;
            }
            if (input.was_mouse_pressed(MouseButton::Left)) {
                window->set_cursor_captured(true);
            } else if (!input.is_mouse_down(MouseButton::Left) && window->cursor_captured()) {
                window->set_cursor_captured(false);
            }

            const u32 width = window->framebuffer_width();
            const u32 height = window->framebuffer_height();
            if (width == 0U || height == 0U) {
                continue;
            }
            if (window->was_resized()) {
                renderer->resize(width, height);
            }

            const auto now = std::chrono::steady_clock::now();
            f32 delta = std::chrono::duration<f32>(now - previous).count();
            previous = now;
            delta = clamp(delta, 0.0F, 0.1F);
            elapsed += delta;

            game.update(input, delta);

            const f32 aspect = static_cast<f32>(width) / static_cast<f32>(height);
            const VirtualSize virtual_size = compute_virtual_size(aspect, config_.post.virtual_height);
            frame.context.time = elapsed;
            frame.context.delta_seconds = delta;
            frame.context.aspect = aspect;
            frame.context.virtual_width = virtual_size.width;
            frame.context.virtual_height = virtual_size.height;
            frame.context.frame_index = frame_index;
            game.build_frame(frame);
            renderer->render(frame);
            ++frame_index;
        }

        renderer->shutdown();
        return 0;
    } catch (const std::exception& error) {
        logger_.error("windowed run failed: ", error.what());
        if (renderer) {
            renderer->shutdown();
        }
        return 1;
    }
}

auto Application::run_headless(Game& game) -> int {
    try {
        game.on_start();
        VulkanRenderer renderer(nullptr, logger_);
        RendererConfig renderer_config{};
        renderer_config.width = config_.window.width;
        renderer_config.height = config_.window.height;
        renderer_config.vsync = false;
        renderer_config.validation = config_.validation;
        renderer_config.headless = true;
        renderer.initialize(renderer_config, game.mesh_library());

        const u32 frames = std::max(config_.headless_frames, 1U);
        const u32 width = std::max(config_.window.width, 1U);
        const u32 height = std::max(config_.window.height, 1U);
        const f32 aspect = static_cast<f32>(width) / static_cast<f32>(height);
        const VirtualSize virtual_size = compute_virtual_size(aspect, config_.post.virtual_height);

        Frame frame;
        frame.post = config_.post;
        InputState input;
        for (u32 index = 0; index < frames; ++index) {
            game.update(input, 1.0F / 60.0F);
            input.new_frame();
            frame.context.time = static_cast<f32>(index) * (1.0F / 60.0F);
            frame.context.delta_seconds = 1.0F / 60.0F;
            frame.context.aspect = aspect;
            frame.context.virtual_width = virtual_size.width;
            frame.context.virtual_height = virtual_size.height;
            frame.context.frame_index = index;
            game.build_frame(frame);
            renderer.render(frame);
        }

        if (!config_.screenshot_path.empty()) {
            std::vector<u8> pixels;
            u32 captured_width = 0;
            u32 captured_height = 0;
            if (!renderer.capture(pixels, captured_width, captured_height)) {
                logger_.error("headless capture is not available");
                renderer.shutdown();
                return 1;
            }
            std::string error;
            if (!write_ppm(config_.screenshot_path, pixels, captured_width, captured_height, &error)) {
                logger_.error("screenshot failed: ", error);
                renderer.shutdown();
                return 1;
            }
            logger_.info("screenshot written: ", config_.screenshot_path);
        }

        renderer.shutdown();
        return 0;
    } catch (const std::exception& error) {
        logger_.error("headless run failed: ", error.what());
        return 1;
    }
}

}  // namespace dk
