#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <thread>

#include "domkrat3d/engine/application.hpp"
#include "domkrat3d/platform/audio.hpp"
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
        auto audio = create_audio_engine(config_.headless);
        game.set_audio(audio.get());
        audio->start();
        game.on_start();
        renderer = std::make_unique<VulkanRenderer>(window->native_handle(), logger_);
        const f32 initial_aspect =
            static_cast<f32>(window->framebuffer_width()) / static_cast<f32>(std::max(window->framebuffer_height(), 1U));
        const PostFxSettings initial_post = game.post_settings();
        const VirtualSize initial_virtual =
            compute_virtual_size(initial_aspect,
                                 initial_post.virtual_height,
                                 window->framebuffer_height(),
                                 initial_post.render_scale);
        RendererConfig renderer_config{};
        renderer_config.width = window->framebuffer_width();
        renderer_config.height = window->framebuffer_height();
        renderer_config.virtual_width = initial_virtual.width;
        renderer_config.virtual_height = initial_virtual.height;
        renderer_config.vsync = config_.vsync;
        renderer_config.validation = config_.validation;
        renderer_config.headless = false;
        renderer->initialize(renderer_config, game.mesh_library(), game.texture_overrides());

        Frame frame;
        frame.post = config_.post;
        auto previous = std::chrono::steady_clock::now();
        f32 elapsed = 0.0F;
        u64 frame_index = 0;

        while (!window->should_close()) {
            window->poll_events();
            InputState& input = window->input();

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

            input.viewport_width = width;
            input.viewport_height = height;
            game.update(input, delta);
            if (game.wants_quit()) {
                break;
            }
            if (game.wants_cursor_capture() && !window->cursor_captured()) {
                window->set_cursor_captured(true);
            } else if (!game.wants_cursor_capture() && window->cursor_captured()) {
                window->set_cursor_captured(false);
            }

            const f32 aspect = static_cast<f32>(width) / static_cast<f32>(height);
            const PostFxSettings post = game.post_settings();
            const VirtualSize virtual_size =
                compute_virtual_size(aspect, post.virtual_height, height, post.render_scale);
            frame.context.time = elapsed;
            frame.context.delta_seconds = delta;
            frame.context.aspect = aspect;
            frame.context.virtual_width = virtual_size.width;
            frame.context.virtual_height = virtual_size.height;
            frame.context.frame_index = frame_index;
            game.build_frame(frame);
            renderer->render(frame);
            if (config_.stats && (frame_index % 120U) == 0U) {
                logger_.info("frame ", frame_index,
                             " fps=", 1.0F / std::max(delta, 1.0e-4F),
                             " visible=", frame.stats.visible,
                             " draws=", frame.stats.draw_calls,
                             " tris=", frame.stats.triangles);
            }
            ++frame_index;
            if (config_.target_fps > 0U) {
                const auto deadline =
                    previous + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                                   std::chrono::duration<double>(1.0 / static_cast<double>(config_.target_fps)));
                std::this_thread::sleep_until(deadline);
            }
        }

        renderer->shutdown();
        audio->stop();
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
        auto audio = create_audio_engine(true);
        game.set_audio(audio.get());
        audio->start();
        game.on_start();
        VulkanRenderer renderer(nullptr, logger_);
        const u32 width = std::max(config_.window.width, 1U);
        const u32 height = std::max(config_.window.height, 1U);
        const f32 aspect = static_cast<f32>(width) / static_cast<f32>(height);
        const PostFxSettings post = game.post_settings();
        const VirtualSize virtual_size =
            compute_virtual_size(aspect, post.virtual_height, height, post.render_scale);
        const u32 frames = std::max(config_.headless_frames, 1U);
        RendererConfig renderer_config{};
        renderer_config.width = width;
        renderer_config.height = height;
        renderer_config.virtual_width = virtual_size.width;
        renderer_config.virtual_height = virtual_size.height;
        renderer_config.vsync = false;
        renderer_config.validation = config_.validation;
        renderer_config.headless = true;
        renderer.initialize(renderer_config, game.mesh_library(), game.texture_overrides());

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
        audio->stop();
        return 0;
    } catch (const std::exception& error) {
        logger_.error("headless run failed: ", error.what());
        return 1;
    }
}

}  // namespace dk
