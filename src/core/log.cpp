#include <iostream>

#include "domkrat3d/core/log.hpp"

namespace dk {

auto to_string(LogLevel level) noexcept -> const char* {
    switch (level) {
        case LogLevel::Trace:
            return "TRACE";
        case LogLevel::Debug:
            return "DEBUG";
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warning:
            return "WARNING";
        case LogLevel::Error:
            return "ERROR";
    }
    return "INFO";
}

ConsoleSink::ConsoleSink(bool use_color) noexcept
    : use_color_(use_color) {}

void ConsoleSink::write(const LogRecord& record) {
    const char* color = "";
    if (use_color_) {
        switch (record.level) {
            case LogLevel::Trace:
                color = "\033[0;37m";
                break;
            case LogLevel::Debug:
                color = "\033[0;36m";
                break;
            case LogLevel::Info:
                color = "\033[0;32m";
                break;
            case LogLevel::Warning:
                color = "\033[1;33m";
                break;
            case LogLevel::Error:
                color = "\033[1;31m";
                break;
        }
    }
    const char* reset = (use_color_ && color[0] != '\0') ? "\033[0m" : "";
    std::cout << color << "[" << to_string(record.level) << "] " << record.message << reset << '\n';
}

void MemorySink::write(const LogRecord& record) {
    records_.push_back(record);
}

void MemorySink::clear() noexcept {
    records_.clear();
}

auto MemorySink::records() const noexcept -> const std::vector<LogRecord>& {
    return records_;
}

auto MemorySink::count(LogLevel level) const noexcept -> usize {
    usize total = 0;
    for (const LogRecord& record : records_) {
        if (record.level == level) {
            ++total;
        }
    }
    return total;
}

Logger::Logger(LogLevel minimum)
    : minimum_(minimum) {}

void Logger::set_minimum(LogLevel minimum) noexcept {
    minimum_ = minimum;
}

auto Logger::minimum() const noexcept -> LogLevel {
    return minimum_;
}

void Logger::add_sink(LogSink* sink) noexcept {
    if (sink != nullptr) {
        sinks_.push_back(sink);
    }
}

void Logger::clear_sinks() noexcept {
    sinks_.clear();
}

void Logger::log(LogLevel level, std::string_view message) {
    if (level < minimum_) {
        return;
    }
    const LogRecord record{level, std::string(message)};
    for (LogSink* sink : sinks_) {
        sink->write(record);
    }
}

}  // namespace dk
