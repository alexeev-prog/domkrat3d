#pragma once

#include <span>
#include <string>
#include <string_view>

#include "domkrat3d/core/types.hpp"

namespace dk {

struct CliOptions {
    bool headless{false};
    bool validation{false};
    bool help{false};
    bool vsync{true};
    bool stats{false};
    bool menu{false};
    bool settings{false};
    bool debug{false};
    u32 fps{0};
    u32 level{0};
    u32 frames{1};
    u32 width{1280};
    u32 height{720};
    u64 seed{0x5EED5EEDULL};
    std::string screenshot_path;
    std::string assets{"assets"};
    std::string preset{"ps2-wide"};
};

struct CliParseResult {
    CliOptions options;
    std::string error;
    bool ok{true};
};

[[nodiscard]] auto parse_cli(std::span<const std::string_view> arguments) -> CliParseResult;
[[nodiscard]] auto cli_usage() -> std::string;

}  // namespace dk
