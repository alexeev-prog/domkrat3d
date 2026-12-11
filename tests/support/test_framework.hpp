#pragma once

#include <cmath>
#include <exception>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace dk::test {

struct Failure : std::exception {
    explicit Failure(std::string text)
        : message(std::move(text)) {}
    [[nodiscard]] auto what() const noexcept -> const char* override {
        return message.c_str();
    }
    std::string message;
};

struct Case {
    const char* name;
    void (*function)();
};

inline auto registry() -> std::vector<Case>& {
    static std::vector<Case> cases;
    return cases;
}

struct Registrar {
    Registrar(const char* name, void (*function)()) {
        registry().push_back({name, function});
    }
};

inline void fail(const char* file, int line, const std::string& message) {
    std::ostringstream stream;
    stream << file << ':' << line << ": " << message;
    throw Failure(stream.str());
}

template <typename A, typename B>
void require_equal(const A& a, const B& b, const char* file, int line, const char* expression) {
    if (!(a == b)) {
        fail(file, line, std::string("expected ") + expression);
    }
}

inline void require_near(double a, double b, double epsilon, const char* file, int line, const char* expression) {
    if (std::abs(a - b) > epsilon) {
        std::ostringstream stream;
        stream << expression << " (left=" << a << ", right=" << b << ", epsilon=" << epsilon << ')';
        fail(file, line, stream.str());
    }
}

}  // namespace dk::test

#define DK_TEST_CASE(name)                                                     \
    static void test_##name();                                                 \
    static const ::dk::test::Registrar registrar_##name(#name, &test_##name);   \
    static void test_##name()

#define DK_REQUIRE(expression)                                                 \
    do {                                                                       \
        if (!(expression)) {                                                   \
            ::dk::test::fail(__FILE__, __LINE__, "requirement failed: " #expression); \
        }                                                                      \
    } while (false)

#define DK_REQUIRE_EQ(...)                                                     \
    do {                                                                       \
        const auto dk_values = std::make_tuple(__VA_ARGS__);                   \
        ::dk::test::require_equal(std::get<0>(dk_values),                      \
                                  std::get<1>(dk_values),                      \
                                  __FILE__,                                    \
                                  __LINE__,                                    \
                                  #__VA_ARGS__);                               \
    } while (false)

#define DK_REQUIRE_NEAR(...)                                                   \
    do {                                                                       \
        const auto dk_values = std::make_tuple(__VA_ARGS__);                   \
        ::dk::test::require_near(static_cast<double>(std::get<0>(dk_values)), \
                                 static_cast<double>(std::get<1>(dk_values)), \
                                 static_cast<double>(std::get<2>(dk_values)), \
                                 __FILE__,                                     \
                                 __LINE__,                                     \
                                 #__VA_ARGS__);                                \
    } while (false)

#define DK_REQUIRE_THROWS(expression, exception_type)                          \
    do {                                                                       \
        bool caught = false;                                                   \
        try {                                                                  \
            static_cast<void>(expression);                                     \
        } catch (const exception_type&) {                                      \
            caught = true;                                                     \
        }                                                                      \
        if (!caught) {                                                         \
            ::dk::test::fail(__FILE__, __LINE__, "expected exception: " #exception_type); \
        }                                                                      \
    } while (false)
