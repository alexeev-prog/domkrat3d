#include <fstream>
#include <ostream>
#include <string>

#include "domkrat3d/render/screenshot.hpp"

namespace dk {

namespace {

auto fail(std::string* error, const std::string& message) -> bool {
    if (error != nullptr) {
        *error = message;
    }
    return false;
}

}  // namespace

auto ppm_header(u32 width, u32 height) -> std::string {
    return "P6\n" + std::to_string(width) + " " + std::to_string(height) + "\n255\n";
}

auto write_ppm(std::ostream& output,
               std::span<const u8> rgba,
               u32 width,
               u32 height,
               std::string* error) -> bool {
    if (width == 0U || height == 0U) {
        return fail(error, "screenshot has zero dimensions");
    }
    const usize expected = static_cast<usize>(width) * static_cast<usize>(height) * 4U;
    if (rgba.size() < expected) {
        return fail(error, "screenshot buffer is smaller than the image");
    }

    output << ppm_header(width, height);
    if (!output) {
        return fail(error, "cannot write screenshot header");
    }

    std::string row;
    row.resize(static_cast<usize>(width) * 3U);
    for (u32 y = 0; y < height; ++y) {
        for (u32 x = 0; x < width; ++x) {
            const usize source = ((static_cast<usize>(y) * width) + x) * 4U;
            const usize target = static_cast<usize>(x) * 3U;
            row[target] = static_cast<char>(rgba[source]);
            row[target + 1U] = static_cast<char>(rgba[source + 1U]);
            row[target + 2U] = static_cast<char>(rgba[source + 2U]);
        }
        output.write(row.data(), static_cast<std::streamsize>(row.size()));
        if (!output) {
            return fail(error, "cannot write screenshot pixels");
        }
    }

    if (error != nullptr) {
        error->clear();
    }
    return true;
}

auto write_ppm(const std::filesystem::path& path,
               std::span<const u8> rgba,
               u32 width,
               u32 height,
               std::string* error) -> bool {
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) {
        return fail(error, "cannot open screenshot file for writing");
    }
    return write_ppm(stream, rgba, width, height, error);
}

}  // namespace dk
