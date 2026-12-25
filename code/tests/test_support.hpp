// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string_view>

namespace hsm_test {

inline void check(bool passed, const char* expression, const char* file, int line) noexcept
{
    if (!passed) {
        std::fprintf(stderr, "%s:%d: check failed: %s\n", file, line, expression);
        std::exit(EXIT_FAILURE);
    }
}

struct TestCase {
    const char* name;
    void (*run)();
};

inline int run(int argc, char** argv, std::initializer_list<TestCase> tests)
{
    if (argc == 1) {
        for (const auto& test : tests) {
            std::printf("Running %s\n", test.name);
            test.run();
        }
        return EXIT_SUCCESS;
    }
    if (argc == 2) {
        for (const auto& test : tests) {
            if (std::string_view{argv[1]} == test.name) {
                test.run();
                return EXIT_SUCCESS;
            }
        }
        std::fprintf(stderr, "Unknown test: %s\n", argv[1]);
    } else {
        std::fprintf(stderr, "Usage: %s [test_name]\n", argv[0]);
    }
    return EXIT_FAILURE;
}

// Record the exact sequence of observations made in synchronous callbacks.
template<class Entry>
class Trace {
public:
    void add(const Entry& entry) noexcept
    {
        check(size_ < entries_.size(), "Test trace exceeded its capacity", __FILE__, __LINE__);
        entries_[size_++] = entry;
    }

    void clear() noexcept { size_ = 0; }

    bool matches(std::initializer_list<Entry> expected) const noexcept
    {
        return size_ == expected.size() &&
               std::equal(expected.begin(), expected.end(), entries_.begin());
    }

private:
    std::array<Entry, 64> entries_{};
    std::size_t size_ = 0;
};

} // namespace hsm_test

// Keep checks enabled under NDEBUG and include the expression in CTest output.
#define HSM_CHECK(...)                                                                             \
    ::hsm_test::check(static_cast<bool>((__VA_ARGS__)), #__VA_ARGS__, __FILE__, __LINE__)
#define HSM_TEST_CASE(function) {#function, &function}
