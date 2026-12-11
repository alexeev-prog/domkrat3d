#pragma once

#include <vector>

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/render/frame.hpp"

namespace dk {

struct RendererConfig {
    u32 width{1280};
    u32 height{720};
    u32 virtual_width{640};
    u32 virtual_height{360};
    bool vsync{true};
    bool validation{false};
    bool headless{false};
};

class IRenderer {
  public:
    virtual ~IRenderer() = default;

    virtual void initialize(const RendererConfig& config,
                            const MeshLibrary& library,
                            const TextureOverrides* overrides = nullptr) = 0;
    virtual void shutdown() = 0;
    virtual void resize(u32 width, u32 height) = 0;
    virtual void render(Frame& frame) = 0;
    [[nodiscard]] virtual auto headless() const noexcept -> bool = 0;
    [[nodiscard]] virtual auto capture(std::vector<u8>& rgba, u32& width, u32& height) const -> bool = 0;
};

class NullRenderer final : public IRenderer {
  public:
    void initialize(const RendererConfig& config,
                    const MeshLibrary& library,
                    const TextureOverrides* overrides = nullptr) override;
    void shutdown() override;
    void resize(u32 width, u32 height) override;
    void render(Frame& frame) override;
    [[nodiscard]] auto headless() const noexcept -> bool override {
        return true;
    }
    [[nodiscard]] auto capture(std::vector<u8>& rgba, u32& width, u32& height) const -> bool override;

    [[nodiscard]] auto frame_count() const noexcept -> u32 {
        return frame_count_;
    }
    [[nodiscard]] auto last_stats() const noexcept -> const FrameStats& {
        return last_stats_;
    }
    [[nodiscard]] auto width() const noexcept -> u32 {
        return width_;
    }
    [[nodiscard]] auto height() const noexcept -> u32 {
        return height_;
    }

  private:
    RendererConfig config_{};
    u32 frame_count_{0};
    u32 width_{0};
    u32 height_{0};
    FrameStats last_stats_{};
};

}  // namespace dk
