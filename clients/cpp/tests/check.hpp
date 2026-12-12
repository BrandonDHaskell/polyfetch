#ifndef POLYFETCH_TESTS_CHECK_H
#define POLYFETCH_TESTS_CHECK_H

// A minimal check helper for the tests: no test library, per the client's
// one-dependency rule. Unlike assert(), these checks stay on in release builds
// (the default build type here defines NDEBUG), and a failure is reported and
// counted rather than aborting, so one run shows every failing check.

#include <iostream>
#include <string>

namespace check {

inline int& failures() {
    static int count = 0;
    return count;
}

inline void fail(const char* file, int line, const std::string& what) {
    std::cerr << file << ":" << line << ": check failed: " << what << "\n";
    ++failures();
}

template <typename A, typename B>
void equal(const char* file, int line, const char* expr, const A& actual, const B& expected) {
    if (!(actual == expected)) {
        std::cerr << file << ":" << line << ": check failed: " << expr << "\n"
                  << "  actual:   " << actual << "\n"
                  << "  expected: " << expected << "\n";
        ++failures();
    }
}

// Call at the end of main: prints a summary and returns the exit status.
inline int finish(const char* name) {
    if (failures() == 0) {
        std::cout << name << ": all checks passed\n";
        return 0;
    }
    std::cerr << name << ": " << failures() << " check(s) failed\n";
    return 1;
}

}  // namespace check

#define CHECK(cond) \
    do { \
        if (!(cond)) check::fail(__FILE__, __LINE__, #cond); \
    } while (0)

#define CHECK_EQ(actual, expected) \
    check::equal(__FILE__, __LINE__, #actual " == " #expected, (actual), (expected))

#endif  // POLYFETCH_TESTS_CHECK_H
