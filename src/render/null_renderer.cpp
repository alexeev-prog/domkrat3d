#include "domkrat3d/render/renderer.hpp"

namespace dk {

void NullRenderer::initialize(const RendererConfig& config,
                              const MeshLibrary& library,
                              const TextureOverrides* overrides) {
    static_cast<void>(library);
    static_cast<void>(overrides);
    config_ = config;
    width_ = config.width;
    height_ = config.height;
    frame_count_ = 0;
    last_stats_ = {};
}

void NullRenderer::shutdown() {
    frame_count_ = 0;
}

void NullRenderer::resize(u32 width, u32 height) {
    width_ = width;
    height_ = height;
}

void NullRenderer::render(Frame& frame) {
    ++frame_count_;
    last_stats_ = frame.stats;
}

auto NullRenderer::capture(std::vector<u8>& rgba, u32& width, u32& height) const -> bool {
    static_cast<void>(rgba);
    width = width_;
    height = height_;
    return false;
}

}  // namespace dk
