#pragma once

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace phonebook::tests {

struct TestCaseInfo {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCaseInfo>& registry() {
    static std::vector<TestCaseInfo> cases;
    return cases;
}

struct TestRegistrar {
    TestRegistrar(const char* name, std::function<void()> fn) {
        registry().push_back(TestCaseInfo{name, std::move(fn)});
    }
};

struct AssertionFailure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct TestContext {
    int failures = 0;

    static TestContext& current() {
        static TestContext ctx;
        return ctx;
    }
};

inline void reportFailure(const char* file, int line, const std::string& message, bool fatal) {
    ++TestContext::current().failures;
    std::cerr << "  [FAIL] " << file << ":" << line << " - " << message << "\n";
    if (fatal) {
        throw AssertionFailure(message);
    }
}

}

#define PB_CONCAT_INNER(a, b) a##b
#define PB_CONCAT(a, b) PB_CONCAT_INNER(a, b)

#define TEST_CASE(name)                                                                            \
    static void PB_CONCAT(pb_test_fn_, __LINE__)();                                                \
    static ::phonebook::tests::TestRegistrar PB_CONCAT(pb_test_reg_, __LINE__)(                    \
        name, &PB_CONCAT(pb_test_fn_, __LINE__));                                                  \
    static void PB_CONCAT(pb_test_fn_, __LINE__)()

#define CHECK(...)                                                                                 \
    do {                                                                                           \
        if (!(__VA_ARGS__)) {                                                                      \
            ::phonebook::tests::reportFailure(__FILE__, __LINE__, "CHECK failed: " #__VA_ARGS__,   \
                                              false);                                              \
        }                                                                                          \
    } while (false)

#define REQUIRE(...)                                                                               \
    do {                                                                                           \
        if (!(__VA_ARGS__)) {                                                                      \
            ::phonebook::tests::reportFailure(__FILE__, __LINE__, "REQUIRE failed: " #__VA_ARGS__, \
                                              true);                                               \
        }                                                                                          \
    } while (false)

#define CHECK_EQ(lhs, rhs)                                                                         \
    do {                                                                                           \
        const auto& pb_lhs = (lhs);                                                                \
        const auto& pb_rhs = (rhs);                                                                \
        if (!(pb_lhs == pb_rhs)) {                                                                 \
            std::ostringstream pb_oss;                                                             \
            pb_oss << "CHECK_EQ failed: " #lhs " == " #rhs;                                        \
            ::phonebook::tests::reportFailure(__FILE__, __LINE__, pb_oss.str(), false);            \
        }                                                                                          \
    } while (false)

#define REQUIRE_EQ(lhs, rhs)                                                                       \
    do {                                                                                           \
        const auto& pb_lhs = (lhs);                                                                \
        const auto& pb_rhs = (rhs);                                                                \
        if (!(pb_lhs == pb_rhs)) {                                                                 \
            std::ostringstream pb_oss;                                                             \
            pb_oss << "REQUIRE_EQ failed: " #lhs " == " #rhs;                                      \
            ::phonebook::tests::reportFailure(__FILE__, __LINE__, pb_oss.str(), true);             \
        }                                                                                          \
    } while (false)

#define CHECK_THROWS(stmt)                                                                         \
    do {                                                                                           \
        bool pb_threw = false;                                                                     \
        try {                                                                                      \
            stmt;                                                                                  \
        } catch (...) {                                                                            \
            pb_threw = true;                                                                       \
        }                                                                                          \
        if (!pb_threw) {                                                                           \
            ::phonebook::tests::reportFailure(                                                     \
                __FILE__, __LINE__, "CHECK_THROWS failed (no exception): " #stmt, false);          \
        }                                                                                          \
    } while (false)
