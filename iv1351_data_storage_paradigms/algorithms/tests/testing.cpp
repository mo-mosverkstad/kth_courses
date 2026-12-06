// Minimal test helper shared by all tests: include it, use the CHECK macros,
// and end main() with `return testing::summary("name");`.
#pragma once

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

namespace testing {

inline int& checks()   { static int n = 0; return n; }
inline int& failures() { static int n = 0; return n; }

inline void record(bool ok, const char* expr, const char* file, int line, const std::string& detail = "") {
    ++checks();
    if (!ok) {
        ++failures();
        std::cerr << "  FAIL " << file << ":" << line << "  " << expr;
        if (!detail.empty()) std::cerr << "  (" << detail << ")";
        std::cerr << "\n";
    }
}

template <class A, class B>
inline std::string describe(const A& a, const B& b) {
    std::ostringstream os;
    os << "got " << a << ", expected " << b;
    return os.str();
}

inline int summary(const char* name) {
    std::cout << name << ": " << (checks() - failures()) << "/" << checks() << " checks passed\n";
    return failures() == 0 ? 0 : 1;
}

}  // namespace testing

#define CHECK(cond) ::testing::record(static_cast<bool>(cond), #cond, __FILE__, __LINE__)
#define CHECK_EQ(actual, expected)                                                        \
    do {                                                                                  \
        const auto& check_a_ = (actual);                                                  \
        const auto& check_e_ = (expected);                                                \
        ::testing::record(check_a_ == check_e_, #actual " == " #expected, __FILE__,      \
                          __LINE__, ::testing::describe(check_a_, check_e_));             \
    } while (0)
#define CHECK_NEAR(actual, expected, eps)                                                 \
    do {                                                                                  \
        const double check_a_ = static_cast<double>(actual);                              \
        const double check_e_ = static_cast<double>(expected);                            \
        ::testing::record(std::fabs(check_a_ - check_e_) <= (eps),                        \
                          #actual " ~= " #expected, __FILE__, __LINE__,                   \
                          ::testing::describe(check_a_, check_e_));                       \
    } while (0)
