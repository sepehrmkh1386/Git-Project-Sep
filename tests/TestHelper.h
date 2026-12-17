#pragma once
#include <iostream>
#include <string>
using namespace std;

// Tiny test helper (no external framework). Counts failures; main returns them.
static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        g_checks++;                                                          \
        if (!(cond)) {                                                       \
            g_failures++;                                                    \
            cout << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #cond  \
                 << endl;                                                    \
        }                                                                    \
    } while (0)

#define CHECK_THROWS(expr, ExceptionType)                                    \
    do {                                                                     \
        g_checks++;                                                          \
        bool thrown = false;                                                 \
        try { expr; } catch (const ExceptionType&) { thrown = true; }        \
        if (!thrown) {                                                       \
            g_failures++;                                                    \
            cout << "FAIL " << __FILE__ << ":" << __LINE__                   \
                 << "  expected " << #ExceptionType << " from " << #expr     \
                 << endl;                                                    \
        }                                                                    \
    } while (0)

#define TEST_SUMMARY()                                                       \
    (cout << (g_failures == 0 ? "ALL PASSED" : "FAILED") << " (" << g_checks \
          << " checks, " << g_failures << " failures)" << endl,              \
     g_failures == 0 ? 0 : 1)
