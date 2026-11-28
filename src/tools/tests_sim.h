#pragma once
// Check macros and the simulation's tests (included by tests.cpp only).

#include <cstdio>

namespace g2::test {
extern int g_failures;
extern int g_checks;
void runSimTests();
}  // namespace g2::test

#define G2_CHECK_MSG(cond, msg)                                                                       \
    do {                                                                                              \
        ++::g2::test::g_checks;                                                                       \
        if (!(cond)) {                                                                                \
            ++::g2::test::g_failures;                                                                 \
            std::printf("FAIL %s:%d: %s (%s)\n", __FILE__, __LINE__, #cond, msg);                     \
        }                                                                                             \
    } while (0)
#define G2_CHECK(cond) G2_CHECK_MSG(cond, "")
#define G2_CHECK_QUIET(cond)                                                                          \
    do {                                                                                              \
        if (!(cond)) {                                                                                \
            ++::g2::test::g_checks;                                                                   \
            ++::g2::test::g_failures;                                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                               \
        }                                                                                             \
    } while (0)
