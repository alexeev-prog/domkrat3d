#include <exception>
#include <iostream>
#include <string>

#include "support/test_framework.hpp"

auto main() -> int {
    const auto& cases = dk::test::registry();
    std::size_t passed = 0;
    std::size_t failed = 0;

    for (const dk::test::Case& test_case : cases) {
        try {
            test_case.function();
            ++passed;
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "[FAIL] " << test_case.name << "\n       " << error.what() << '\n';
        } catch (...) {
            ++failed;
            std::cerr << "[FAIL] " << test_case.name << "\n       unknown exception\n";
        }
    }

    std::cout << passed << " passed, " << failed << " failed, " << cases.size() << " total\n";
    return failed == 0U ? 0 : 1;
}
