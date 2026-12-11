#pragma once

#include <filesystem>
#include <iosfwd>
#include <span>
#include <string>

#include "domkrat3d/core/types.hpp"

namespace dk {

[[nodiscard]] auto write_ppm(std::ostream& output,
                             std::span<const u8> rgba,
                             u32 width,
                             u32 height,
                             std::string* error = nullptr) -> bool;

[[nodiscard]] auto write_ppm(const std::filesystem::path& path,
                             std::span<const u8> rgba,
                             u32 width,
                             u32 height,
                             std::string* error = nullptr) -> bool;

[[nodiscard]] auto ppm_header(u32 width, u32 height) -> std::string;

}  // namespace dk
