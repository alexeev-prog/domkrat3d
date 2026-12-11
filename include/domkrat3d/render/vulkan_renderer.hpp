#pragma once

#include <memory>

#include "domkrat3d/core/log.hpp"
#include "domkrat3d/render/renderer.hpp"

namespace dk {

class VulkanRenderer final : public IRenderer {
  public:
    VulkanRenderer(void* native_window, Logger& logger);
    ~VulkanRenderer() override;

    VulkanRenderer(const VulkanRenderer&) = delete;
    auto operator=(const VulkanRenderer&) -> VulkanRenderer& = delete;

    void initialize(const RendererConfig& config,
                    const MeshLibrary& library,
                    const TextureOverrides* overrides = nullptr) override;
    void shutdown() override;
    void resize(u32 width, u32 height) override;
    void render(Frame& frame) override;
    [[nodiscard]] auto headless() const noexcept -> bool override;
    [[nodiscard]] auto capture(std::vector<u8>& rgba, u32& width, u32& height) const -> bool override;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace dk
