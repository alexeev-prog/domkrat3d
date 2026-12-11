#pragma once

#include <string>

#include "domkrat3d/core/log.hpp"
#include "domkrat3d/engine/game.hpp"
#include "domkrat3d/platform/window.hpp"
#include "domkrat3d/render/post_fx.hpp"

namespace dk {

struct AppConfig {
    WindowConfig window{};
    bool headless{false};
    bool validation{false};
    u32 headless_frames{1};
    u32 target_fps{0};
    bool stats{false};
    bool vsync{true};
    std::string screenshot_path;
    PostFxSettings post{};
};

class Application {
  public:
    Application(AppConfig config, Logger& logger);

    [[nodiscard]] auto run(Game& game) -> int;

  private:
    [[nodiscard]] auto run_windowed(Game& game) -> int;
    [[nodiscard]] auto run_headless(Game& game) -> int;

    AppConfig config_;
    Logger& logger_;
};

}  // namespace dk
