#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "domkrat3d/assets/palette.hpp"
#include "domkrat3d/engine/application.hpp"
#include "domkrat3d/game/cli.hpp"
#include "domkrat3d/render/post_fx.hpp"
#include "shard_run_game.hpp"

auto main(int argc, char** argv) -> int {
    std::vector<std::string_view> arguments;
    arguments.reserve(static_cast<std::size_t>(argc > 0 ? argc - 1 : 0));
    for (int index = 1; index < argc; ++index) {
        arguments.emplace_back(argv[index]);
    }

    const dk::CliParseResult parsed = dk::parse_cli(arguments);
    if (!parsed.ok) {
        std::cerr << "error: " << parsed.error << "\n\n" << dk::cli_usage();
        return 2;
    }
    if (parsed.options.help) {
        std::cout << dk::cli_usage();
        return 0;
    }

    const dk::PostFxSettings post = dk::PostFxSettings::preset(dk::parse_preset(parsed.options.preset));
    std::string post_error;
    if (!post.validate(&post_error)) {
        std::cerr << "error: invalid post-processing settings: " << post_error << '\n';
        return 2;
    }

    dk::AppConfig config{};
    config.window.width = parsed.options.width;
    config.window.height = parsed.options.height;
    config.window.title = "SHARD RUN / domkrat3d";
    config.headless = parsed.options.headless;
    config.validation = parsed.options.validation;
    config.headless_frames = parsed.options.frames;
    config.screenshot_path = parsed.options.screenshot_path;
    config.post = post;

    dk::ConsoleSink console;
    dk::Logger logger(dk::LogLevel::Info);
    logger.add_sink(&console);
    logger.info("domkrat3d 0.1 // ", parsed.options.headless ? "headless" : "windowed");
    logger.info("preset: ", dk::to_string(dk::parse_preset(parsed.options.preset)));

    shard_run::ShardRunGame game(parsed.options.seed, post, parsed.options.headless);
    dk::Application application(config, logger);
    return application.run(game);
}
