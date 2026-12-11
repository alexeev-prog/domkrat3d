#include <charconv>
#include <string>
#include <utility>

#include "domkrat3d/game/cli.hpp"

namespace dk {

namespace {

auto parse_u32(std::string_view text, u32& value) -> bool {
    if (text.empty()) {
        return false;
    }
    u32 parsed = 0;
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(begin, end, parsed);
    if (result.ec != std::errc{} || result.ptr != end) {
        return false;
    }
    value = parsed;
    return true;
}

auto parse_u64(std::string_view text, u64& value) -> bool {
    if (text.empty()) {
        return false;
    }
    u64 parsed = 0;
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(begin, end, parsed);
    if (result.ec != std::errc{} || result.ptr != end) {
        return false;
    }
    value = parsed;
    return true;
}

struct OptionPiece {
    std::string_view key;
    std::string_view inline_value;
    bool has_inline_value{false};
};

auto split_option(std::string_view argument) -> OptionPiece {
    const usize equals = argument.find('=');
    if (equals == std::string_view::npos) {
        return {argument, {}, false};
    }
    return {argument.substr(0, equals), argument.substr(equals + 1U), true};
}

auto fail(CliParseResult& result, std::string message) -> CliParseResult {
    result.ok = false;
    result.error = std::move(message);
    return result;
}

}  // namespace

auto parse_cli(std::span<const std::string_view> arguments) -> CliParseResult {
    CliParseResult result{};
    bool width_set = false;
    bool height_set = false;

    for (usize index = 0; index < arguments.size(); ++index) {
        const std::string_view argument = arguments[index];
        if (argument.empty()) {
            return fail(result, "empty argument");
        }
        if (argument == "--help" || argument == "-h") {
            result.options.help = true;
            continue;
        }

        const OptionPiece piece = split_option(argument);
        const auto take_value = [&](std::string_view& value) -> bool {
            if (piece.has_inline_value) {
                value = piece.inline_value;
                return true;
            }
            if (index + 1U >= arguments.size()) {
                return false;
            }
            ++index;
            value = arguments[index];
            return true;
        };

        if (piece.key == "--headless") {
            if (piece.has_inline_value) {
                return fail(result, "--headless does not take a value");
            }
            result.options.headless = true;
        } else if (piece.key == "--validation") {
            if (piece.has_inline_value) {
                return fail(result, "--validation does not take a value");
            }
            result.options.validation = true;
        } else if (piece.key == "--no-vsync") {
            if (piece.has_inline_value) {
                return fail(result, "--no-vsync does not take a value");
            }
            result.options.vsync = false;
        } else if (piece.key == "--stats") {
            if (piece.has_inline_value) {
                return fail(result, "--stats does not take a value");
            }
            result.options.stats = true;
        } else if (piece.key == "--menu") {
            if (piece.has_inline_value) {
                return fail(result, "--menu does not take a value");
            }
            result.options.menu = true;
        } else if (piece.key == "--settings") {
            if (piece.has_inline_value) {
                return fail(result, "--settings does not take a value");
            }
            result.options.settings = true;
        } else if (piece.key == "--debug") {
            if (piece.has_inline_value) {
                return fail(result, "--debug does not take a value");
            }
            result.options.debug = true;
        } else if (piece.key == "--fps") {
            std::string_view value;
            if (!take_value(value) || !parse_u32(value, result.options.fps)) {
                return fail(result, "--fps expects a non-negative integer");
            }
        } else if (piece.key == "--level") {
            std::string_view value;
            if (!take_value(value) || !parse_u32(value, result.options.level) || result.options.level > 2U) {
                return fail(result, "--level expects 0, 1 or 2");
            }
        } else if (piece.key == "--frames") {
            std::string_view value;
            if (!take_value(value) || !parse_u32(value, result.options.frames)) {
                return fail(result, "--frames expects a non-negative integer");
            }
        } else if (piece.key == "--width") {
            std::string_view value;
            if (!take_value(value) || !parse_u32(value, result.options.width)) {
                return fail(result, "--width expects a positive integer");
            }
            width_set = true;
        } else if (piece.key == "--height") {
            std::string_view value;
            if (!take_value(value) || !parse_u32(value, result.options.height)) {
                return fail(result, "--height expects a positive integer");
            }
            height_set = true;
        } else if (piece.key == "--seed") {
            std::string_view value;
            if (!take_value(value) || !parse_u64(value, result.options.seed)) {
                return fail(result, "--seed expects an unsigned 64-bit integer");
            }
        } else if (piece.key == "--screenshot") {
            std::string_view value;
            if (!take_value(value) || value.empty()) {
                return fail(result, "--screenshot expects a file path");
            }
            result.options.screenshot_path = std::string(value);
        } else if (piece.key == "--assets") {
            std::string_view value;
            if (!take_value(value) || value.empty()) {
                return fail(result, "--assets expects a directory path");
            }
            result.options.assets = std::string(value);
        } else if (piece.key == "--preset") {
            std::string_view value;
            if (!take_value(value) || value.empty()) {
                return fail(result, "--preset expects a style preset name");
            }
            result.options.preset = std::string(value);
        } else {
            return fail(result, "unknown option: " + std::string(argument));
        }
    }

    if (width_set && result.options.width == 0U) {
        return fail(result, "--width must be greater than zero");
    }
    if (height_set && result.options.height == 0U) {
        return fail(result, "--height must be greater than zero");
    }
    if (result.options.width > 7680U || result.options.height > 4320U) {
        return fail(result, "requested resolution is larger than 7680x4320");
    }

    return result;
}

auto cli_usage() -> std::string {
    return "shard_run [options]\n"
           "  --headless             render without a window and exit\n"
           "  --frames N             number of headless frames (default 1)\n"
           "  --screenshot PATH      write a PPM screenshot after the last frame\n"
           "  --width N              window/output width (default 1280)\n"
           "  --height N             window/output height (default 720)\n"
           "  --seed N               world seed (default 0x5EED5EED)\n"
           "  --preset NAME          ps2-classic, ps2-wide (default), ps2-hd, clean-lowpoly,\n"
           "                         modern-fhd, modern-qhd, modern-uhd, cinematic, ps1, n64,\n"
           "                         dreamcast, crt, vhs, gameboy\n"
           "  --assets DIR           model and texture directory (default: assets)\n"
           "  --no-vsync             disable vertical sync\n"
           "  --fps N                cap the frame rate (0 = uncapped)\n"
           "  --level N              start level 0, 1 or 2 (default 0)\n"
           "  --stats                log frame statistics periodically\n"
           "  --menu                 start on the title/menu screen (headless capture)\n"
           "  --settings             start on the settings screen (headless capture)\n"
           "  --debug                show the frame/debug overlay and periodic stats\n"
           "  --validation           enable Vulkan validation layers when available\n"
           "  --help, -h             show this help\n";
}

}  // namespace dk
