#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "domkrat3d/assets/texture.hpp"

namespace dk {

[[nodiscard]] auto load_ppm(std::string_view bytes, std::string* error = nullptr) -> std::optional<TextureData>;
[[nodiscard]] auto load_texture_file(const std::filesystem::path& path, std::string* error = nullptr)
    -> std::optional<TextureData>;
[[nodiscard]] auto resize_texture(const TextureData& source, u32 width, u32 height) -> TextureData;

}  // namespace dk
