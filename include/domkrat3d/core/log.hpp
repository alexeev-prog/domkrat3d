#pragma once

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "domkrat3d/core/types.hpp"

namespace dk {

enum class LogLevel : u8 { Trace = 0, Debug = 1, Info = 2, Warning = 3, Error = 4 };

[[nodiscard]] auto to_string(LogLevel level) noexcept -> const char*;

struct LogRecord {
    LogLevel level{LogLevel::Info};
    std::string message;
};

class LogSink {
  public:
    virtual ~LogSink() = default;
    virtual void write(const LogRecord& record) = 0;
};

class ConsoleSink final : public LogSink {
  public:
    explicit ConsoleSink(bool use_color = true) noexcept;
    void write(const LogRecord& record) override;

  private:
    bool use_color_;
};

class MemorySink final : public LogSink {
  public:
    void write(const LogRecord& record) override;
    void clear() noexcept;
    [[nodiscard]] auto records() const noexcept -> const std::vector<LogRecord>&;
    [[nodiscard]] auto count(LogLevel level) const noexcept -> usize;

  private:
    std::vector<LogRecord> records_;
};

class Logger {
  public:
    explicit Logger(LogLevel minimum = LogLevel::Info);

    void set_minimum(LogLevel minimum) noexcept;
    [[nodiscard]] auto minimum() const noexcept -> LogLevel;
    void add_sink(LogSink* sink) noexcept;
    void clear_sinks() noexcept;
    void log(LogLevel level, std::string_view message);

    template <typename... Args>
    void trace(Args&&... args) {
        log(LogLevel::Trace, format(std::forward<Args>(args)...));
    }
    template <typename... Args>
    void debug(Args&&... args) {
        log(LogLevel::Debug, format(std::forward<Args>(args)...));
    }
    template <typename... Args>
    void info(Args&&... args) {
        log(LogLevel::Info, format(std::forward<Args>(args)...));
    }
    template <typename... Args>
    void warning(Args&&... args) {
        log(LogLevel::Warning, format(std::forward<Args>(args)...));
    }
    template <typename... Args>
    void error(Args&&... args) {
        log(LogLevel::Error, format(std::forward<Args>(args)...));
    }

  private:
    template <typename... Args>
    static auto format(Args&&... args) -> std::string {
        std::string result;
        append(result, std::forward<Args>(args)...);
        return result;
    }

    template <typename T>
    static void append(std::string& output, T&& value) {
        if constexpr (std::is_same_v<std::decay_t<T>, std::string>) {
            output += value;
        } else if constexpr (std::is_same_v<std::decay_t<T>, std::string_view>) {
            output.append(value.data(), value.size());
        } else if constexpr (std::is_same_v<std::decay_t<T>, const char*> ||
                             std::is_same_v<std::decay_t<T>, char*>) {
            output += value;
        } else if constexpr (std::is_same_v<std::decay_t<T>, char>) {
            output.push_back(value);
        } else {
            output += std::to_string(value);
        }
    }

    template <typename First, typename... Rest>
    static void append(std::string& output, First&& first, Rest&&... rest) {
        append(output, std::forward<First>(first));
        (append(output, std::forward<Rest>(rest)), ...);
    }

    std::vector<LogSink*> sinks_;
    LogLevel minimum_;
};

}  // namespace dk
