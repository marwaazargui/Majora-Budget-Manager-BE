#ifndef TEST_UTIL_H
#define TEST_UTIL_H

// Tiny test helper (no external framework needed).
#include <cmath>
#include <iostream>

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) {                                                              \
            ++g_pass;                                                            \
        } else {                                                                 \
            ++g_fail;                                                            \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #cond \
                      << "\n";                                                   \
        }                                                                        \
    } while (0)

#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-6)

inline int finishTests(const char* name) {
    std::cout << name << ": " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}

#endif
