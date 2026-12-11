#include <charconv>
#include <fstream>
#include <sstream>
#include <utility>

#include "domkrat3d/assets/image_loader.hpp"

namespace dk {

namespace {

struct Cursor {
    std::string_view data;
    usize position{0};
};

auto is_space(char value) noexcept -> bool {
    return value == ' ' || value == '\t' || value == '\n' || value == '\r' || value == '\v' || value == '\f';
}

auto skip_space(Cursor& cursor) noexcept -> void {
    while (cursor.position < cursor.data.size()) {
        const char value = cursor.data[cursor.position];
        if (is_space(value)) {
            ++cursor.position;
            continue;
        }
        if (value == '#') {
            while (cursor.position < cursor.data.size() && cursor.data[cursor.position] != '\n') {
                ++cursor.position;
            }
            continue;
        }
        break;
    }
}

auto next_token(Cursor& cursor) noexcept -> std::string_view {
    skip_space(cursor);
    const usize start = cursor.position;
    while (cursor.position < cursor.data.size() && !is_space(cursor.data[cursor.position])) {
        ++cursor.position;
    }
    return cursor.data.substr(start, cursor.position - start);
}

auto parse_u32(std::string_view token, u32& value) -> bool {
    if (token.empty()) {
        return false;
    }
    const char* begin = token.data();
    const char* end = token.data() + token.size();
    const auto result = std::from_chars(begin, end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

auto fail(std::string* error, std::string message) -> std::optional<TextureData> {
    if (error != nullptr) {
        *error = std::move(message);
    }
    return std::nullopt;
}

auto channel_value(u32 value, u32 maximum) noexcept -> u8 {
    const u32 scaled = (value * 255U) / maximum;
    return static_cast<u8>(scaled > 255U ? 255U : scaled);
}

}  // namespace

auto load_ppm(std::string_view bytes, std::string* error) -> std::optional<TextureData> {
    Cursor cursor{bytes, 0U};
    const std::string_view magic = next_token(cursor);
    const bool binary = magic == "P6";
    if (!binary && magic != "P3") {
        return fail(error, "ppm: expected P6 or P3 header");
    }
    u32 width = 0;
    u32 height = 0;
    u32 maximum = 0;
    if (!parse_u32(next_token(cursor), width) || !parse_u32(next_token(cursor), height) ||
        !parse_u32(next_token(cursor), maximum)) {
        return fail(error, "ppm: malformed dimensions");
    }
    if (width == 0U || height == 0U || maximum == 0U || maximum > 255U) {
        return fail(error, "ppm: unsupported dimensions or channel depth");
    }
    if (width > 8192U || height > 8192U || static_cast<usize>(width) * height > 16U * 1024U * 1024U) {
        return fail(error, "ppm: image is too large");
    }

    TextureData texture;
    texture.width = width;
    texture.height = height;
    texture.pixels.assign(static_cast<usize>(width) * height * 4U, 0U);
    const usize pixel_count = static_cast<usize>(width) * height;

    if (binary) {
        if (cursor.position < cursor.data.size() && is_space(cursor.data[cursor.position])) {
            ++cursor.position;
            if (cursor.position < cursor.data.size() && cursor.data[cursor.position - 1U] == '\r' &&
                cursor.data[cursor.position] == '\n') {
                ++cursor.position;
            }
        }
        const usize available = cursor.data.size() - cursor.position;
        if (available < pixel_count * 3U) {
            return fail(error, "ppm: truncated pixel data");
        }
        const auto* source = reinterpret_cast<const u8*>(cursor.data.data() + cursor.position);
        for (usize index = 0; index < pixel_count; ++index) {
            texture.pixels[index * 4U] = channel_value(source[index * 3U], maximum);
            texture.pixels[index * 4U + 1U] = channel_value(source[index * 3U + 1U], maximum);
            texture.pixels[index * 4U + 2U] = channel_value(source[index * 3U + 2U], maximum);
            texture.pixels[index * 4U + 3U] = 255U;
        }
    } else {
        for (usize index = 0; index < pixel_count; ++index) {
            u32 red = 0;
            u32 green = 0;
            u32 blue = 0;
            if (!parse_u32(next_token(cursor), red) || !parse_u32(next_token(cursor), green) ||
                !parse_u32(next_token(cursor), blue) || red > maximum || green > maximum || blue > maximum) {
                return fail(error, "ppm: malformed ascii pixel data");
            }
            texture.pixels[index * 4U] = channel_value(red, maximum);
            texture.pixels[index * 4U + 1U] = channel_value(green, maximum);
            texture.pixels[index * 4U + 2U] = channel_value(blue, maximum);
            texture.pixels[index * 4U + 3U] = 255U;
        }
    }

    if (error != nullptr) {
        error->clear();
    }
    return texture;
}

auto load_texture_file(const std::filesystem::path& path, std::string* error) -> std::optional<TextureData> {
    const std::string extension = path.extension().string();
    if (extension != ".ppm" && extension != ".pnm") {
        return fail(error, "texture: only binary or ascii PPM (.ppm, .pnm) is supported");
    }
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return fail(error, "texture: cannot open " + path.string());
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return load_ppm(buffer.str(), error);
}

auto resize_texture(const TextureData& source, u32 width, u32 height) -> TextureData {
    if (source.width == 0U || source.height == 0U || width == 0U || height == 0U) {
        return {};
    }
    if (source.width == width && source.height == height) {
        return source;
    }
    TextureData result;
    result.width = width;
    result.height = height;
    result.pixels.assign(static_cast<usize>(width) * height * 4U, 0U);
    for (u32 y = 0; y < height; ++y) {
        const u32 source_y = (y * source.height) / height;
        for (u32 x = 0; x < width; ++x) {
            const u32 source_x = (x * source.width) / width;
            const u32 pixel = source.pixel(source_x, source_y);
            const usize target = ((static_cast<usize>(y) * width) + x) * 4U;
            result.pixels[target] = static_cast<u8>((pixel >> 24U) & 0xFFU);
            result.pixels[target + 1U] = static_cast<u8>((pixel >> 16U) & 0xFFU);
            result.pixels[target + 2U] = static_cast<u8>((pixel >> 8U) & 0xFFU);
            result.pixels[target + 3U] = static_cast<u8>(pixel & 0xFFU);
        }
    }
    return result;
}

}  // namespace dk
