#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>

#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/error.hpp"
#include "domkrat3d/core/log.hpp"
#include "domkrat3d/core/random.hpp"
#include "domkrat3d/core/time.hpp"
#include "support/test_framework.hpp"

using namespace dk;

DK_TEST_CASE(core_random_deterministic) {
    Random a(1234U);
    Random b(1234U);
    Random c(4321U);
    bool differs = false;
    for (int index = 0; index < 32; ++index) {
        const u32 first = a.next_u32();
        const u32 second = b.next_u32();
        const u32 third = c.next_u32();
        DK_REQUIRE_EQ(first, second);
        if (first != third) {
            differs = true;
        }
    }
    DK_REQUIRE(differs);

    Random reset_test(99U);
    const u32 saved = reset_test.next_u32();
    const u64 state = reset_test.state();
    reset_test.reset(99U);
    DK_REQUIRE_EQ(reset_test.next_u32(), saved);
    DK_REQUIRE(state != 0U);
}

DK_TEST_CASE(core_random_ranges) {
    Random random(7U);
    for (int index = 0; index < 200; ++index) {
        const f32 value = random.next_float();
        DK_REQUIRE(value >= 0.0F);
        DK_REQUIRE(value < 1.0F);
        const f32 ranged = random.range(-2.0F, 3.0F);
        DK_REQUIRE(ranged >= -2.0F);
        DK_REQUIRE(ranged <= 3.0F);
        const i32 integer = random.range_int(-3, 3);
        DK_REQUIRE(integer >= -3);
        DK_REQUIRE(integer <= 3);
    }
    DK_REQUIRE_EQ(random.range(5.0F, 5.0F), 5.0F);
    DK_REQUIRE_EQ(random.range(5.0F, 4.0F), 5.0F);
    DK_REQUIRE_EQ(random.range_int(5, 5), 5);
    DK_REQUIRE_EQ(random.range_int(5, 4), 5);
    DK_REQUIRE(!random.chance(0.0F));
    DK_REQUIRE(random.chance(1.0F));
    DK_REQUIRE(random.chance(2.0F));
    const i32 wide = random.range_int(std::numeric_limits<i32>::min(), std::numeric_limits<i32>::max());
    static_cast<void>(wide);
}

DK_TEST_CASE(core_noise) {
    for (u32 index = 0; index < 100U; ++index) {
        const f32 value = hash_unit(index * 37U);
        DK_REQUIRE(value >= 0.0F);
        DK_REQUIRE(value < 1.0F);
        const f32 noise = value_noise(static_cast<f32>(index) * 0.31F, 5U);
        DK_REQUIRE(noise >= 0.0F);
        DK_REQUIRE(noise <= 1.0F);
    }
    const f32 negative = value_noise(-3.25F, 9U);
    DK_REQUIRE(negative >= 0.0F);
    DK_REQUIRE(negative <= 1.0F);
    const f32 near_a = value_noise(10.5F, 1U);
    const f32 near_b = value_noise(10.51F, 1U);
    DK_REQUIRE(std::abs(near_a - near_b) < 0.05F);
    const f32 other_seed = value_noise(10.5F, 2U);
    DK_REQUIRE(std::abs(near_a - other_seed) > 0.0F);
}

DK_TEST_CASE(core_fixed_clock) {
    FixedClock defaults;
    DK_REQUIRE_NEAR(defaults.step_seconds(), 1.0 / 60.0, 1.0e-6);

    FixedClock invalid(0.0F, 0U);
    DK_REQUIRE_NEAR(invalid.step_seconds(), 1.0 / 60.0, 1.0e-6);
    DK_REQUIRE_EQ(invalid.max_steps(), 1U);

    const auto no_time = defaults.advance(0.0F);
    DK_REQUIRE_EQ(no_time.steps, 0U);
    DK_REQUIRE(!defaults.advance(-1.0F).steps);
    DK_REQUIRE(!defaults.advance(std::numeric_limits<f32>::quiet_NaN()).steps);
    DK_REQUIRE(!defaults.advance(std::numeric_limits<f32>::infinity()).steps);

    FixedClock clock(0.01F, 4U);
    const auto one = clock.advance(0.01F);
    DK_REQUIRE_EQ(one.steps, 1U);
    DK_REQUIRE_NEAR(one.alpha, 0.0, 1.0e-5);
    DK_REQUIRE_NEAR(one.elapsed, 0.01, 1.0e-5);

    const auto half = clock.advance(0.005F);
    DK_REQUIRE_EQ(half.steps, 0U);
    DK_REQUIRE_NEAR(half.alpha, 0.5, 1.0e-5);
    const auto complete = clock.advance(0.005F);
    DK_REQUIRE_EQ(complete.steps, 1U);
    DK_REQUIRE_NEAR(complete.elapsed, 0.02, 1.0e-5);

    const auto clamped = clock.advance(0.25F);
    DK_REQUIRE_EQ(clamped.steps, 4U);
    DK_REQUIRE(clamped.clamped);
    DK_REQUIRE(clamped.alpha < 1.0F);

    clock.reset();
    DK_REQUIRE_NEAR(clock.elapsed_seconds(), 0.0, 1.0e-6);
    DK_REQUIRE_EQ(clock.advance(0.0F).alpha, 0.0F);
}

DK_TEST_CASE(core_log_levels_and_sinks) {
    DK_REQUIRE_EQ(std::string(to_string(LogLevel::Trace)), std::string("TRACE"));
    DK_REQUIRE_EQ(std::string(to_string(LogLevel::Debug)), std::string("DEBUG"));
    DK_REQUIRE_EQ(std::string(to_string(LogLevel::Info)), std::string("INFO"));
    DK_REQUIRE_EQ(std::string(to_string(LogLevel::Warning)), std::string("WARNING"));
    DK_REQUIRE_EQ(std::string(to_string(LogLevel::Error)), std::string("ERROR"));
    DK_REQUIRE_EQ(std::string(to_string(static_cast<LogLevel>(99))), std::string("INFO"));

    MemorySink sink;
    Logger logger(LogLevel::Debug);
    logger.add_sink(nullptr);
    logger.add_sink(&sink);
    logger.trace("hidden ", 1);
    logger.debug("value=", 42, " text=", std::string_view{"view"}, " char=", 'x');
    logger.info("raw=", "c-string", " ", std::string{"std-string"});
    logger.warning(2.5F);
    logger.error("bad ", 7U);
    DK_REQUIRE_EQ(sink.count(LogLevel::Trace), 0U);
    DK_REQUIRE_EQ(sink.count(LogLevel::Debug), 1U);
    DK_REQUIRE_EQ(sink.count(LogLevel::Info), 1U);
    DK_REQUIRE_EQ(sink.count(LogLevel::Warning), 1U);
    DK_REQUIRE_EQ(sink.count(LogLevel::Error), 1U);
    DK_REQUIRE_EQ(sink.records().size(), 4U);
    DK_REQUIRE(sink.records()[0].message.find("value=42") != std::string::npos);
    DK_REQUIRE(sink.records()[1].message.find("c-string") != std::string::npos);

    logger.set_minimum(LogLevel::Error);
    logger.warning("ignored");
    DK_REQUIRE_EQ(sink.records().size(), 4U);
    DK_REQUIRE_EQ(logger.minimum(), LogLevel::Error);
    sink.clear();
    DK_REQUIRE(sink.records().empty());
    logger.clear_sinks();
    logger.error("no sink");
    DK_REQUIRE(sink.records().empty());
}

DK_TEST_CASE(core_console_sink) {
    std::ostringstream captured;
    std::streambuf* previous = std::cout.rdbuf(captured.rdbuf());

    ConsoleSink plain(false);
    plain.write({LogLevel::Info, "hello"});
    ConsoleSink colored(true);
    for (const LogLevel level :
         {LogLevel::Trace, LogLevel::Debug, LogLevel::Info, LogLevel::Warning, LogLevel::Error}) {
        colored.write({level, "colored"});
    }

    std::cout.rdbuf(previous);
    const std::string output = captured.str();
    DK_REQUIRE(output.find("[INFO] hello") != std::string::npos);
    DK_REQUIRE(output.find("[WARNING] colored") != std::string::npos);
    DK_REQUIRE(output.find("\033[1;31m") != std::string::npos);
}

DK_TEST_CASE(core_errors) {
    const ErrorCode codes[] = {ErrorCode::InvalidArgument,
                               ErrorCode::WindowCreation,
                               ErrorCode::VulkanUnavailable,
                               ErrorCode::VulkanInitialization,
                               ErrorCode::SurfaceCreation,
                               ErrorCode::DeviceSelection,
                               ErrorCode::SwapchainCreation,
                               ErrorCode::ShaderCompilation,
                               ErrorCode::ResourceCreation,
                               ErrorCode::AssetGeneration};
    for (const ErrorCode code : codes) {
        DK_REQUIRE(std::string(to_string(code)) != "unknown");
    }
    DK_REQUIRE_EQ(std::string(to_string(static_cast<ErrorCode>(99))), std::string("unknown"));

    const EngineError error(ErrorCode::WindowCreation, "cannot open window");
    DK_REQUIRE(error.code() == ErrorCode::WindowCreation);
    DK_REQUIRE(std::string(error.what()).find("window_creation") != std::string::npos);
    DK_REQUIRE(std::string(error.what()).find("cannot open window") != std::string::npos);
}

DK_TEST_CASE(core_color) {
    const Rgba white = Rgba::from_hex(0xFFFFFF);
    DK_REQUIRE_NEAR(white.r, 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(white.g, 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(white.b, 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(white.a, 1.0, 1.0e-5);

    const Rgba color = Rgba::from_hex(0x112233, 0.5F);
    DK_REQUIRE_EQ(color.to_rgba8(), 0x11223380U);
    DK_REQUIRE_NEAR(color.rgb().x, 0x11 / 255.0F, 1.0e-5);
    DK_REQUIRE_EQ(color.with_alpha(1.0F).a, 1.0F);
    DK_REQUIRE_NEAR((color * 2.0F).r, color.r * 2.0F, 1.0e-6);
    const Rgba mixed = color * Rgba{0.5F, 0.5F, 0.5F, 0.5F};
    DK_REQUIRE_NEAR(mixed.r, color.r * 0.5F, 1.0e-6);
    const Rgba faded = lerp(Rgba{0.0F, 0.0F, 0.0F, 0.0F}, Rgba{1.0F, 1.0F, 1.0F, 1.0F}, 0.5F);
    DK_REQUIRE_NEAR(faded.r, 0.5, 1.0e-6);
    DK_REQUIRE_EQ(Rgba{-1.0F, 2.0F, 0.5F, 2.0F}.to_rgba8(), 0x00FF80FFU);
}

namespace {

struct CountingSink final : LogSink {
    explicit CountingSink(bool& destroyed) noexcept
        : destroyed_(destroyed) {}
    ~CountingSink() override {
        destroyed_ = true;
    }
    void write(const LogRecord&) override {}

  private:
    bool& destroyed_;
};

}  // namespace

DK_TEST_CASE(core_log_sink_lifetime) {
    bool destroyed = false;
    {
        CountingSink sink(destroyed);
        Logger logger;
        logger.add_sink(&sink);
        logger.info("sink");
    }
    DK_REQUIRE(destroyed);
}
