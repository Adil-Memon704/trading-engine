#pragma once
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

// ── Counters ────────────────────────────────────────────────
static int g_passed = 0;
static int g_failed = 0;

// ── Macros ──────────────────────────────────────────────────
#define TEST(name)                                              \
    static void name();                                         \
    struct _Reg_##name {                                        \
        _Reg_##name() {                                         \
            std::cout << "  [ RUN  ] " #name "\n";             \
            try { name(); std::cout << "  [ PASS ] " #name "\n"; ++g_passed; } \
            catch (const std::exception& e) {                   \
                std::cout << "  [ FAIL ] " #name ": " << e.what() << "\n"; \
                ++g_failed;                                     \
            }                                                   \
        }                                                       \
    } _reg_##name;                                              \
    static void name()

#define ASSERT_TRUE(expr)                                       \
    do { if (!(expr)) throw std::runtime_error(               \
        "ASSERT_TRUE failed: " #expr                            \
        "  (" __FILE__ ":" + std::to_string(__LINE__) + ")"); } while (0)

#define ASSERT_FALSE(expr)  ASSERT_TRUE(!(expr))

#define ASSERT_EQ(a, b)                                         \
    do { if ((a) != (b)) {                                      \
        throw std::runtime_error(                               \
            std::string("ASSERT_EQ failed: [") + std::to_string(a) + \
            "] != [" + std::to_string(b) + "]"                 \
            "  (" __FILE__ ":" + std::to_string(__LINE__) + ")"); \
    }} while (0)

#define ASSERT_NEAR(a, b, eps)                                  \
    do { if (std::fabs((a)-(b)) > (eps)) {                      \
        throw std::runtime_error(                               \
            std::string("ASSERT_NEAR failed: |") +              \
            std::to_string(a) + " - " + std::to_string(b) +    \
            "| > " + std::to_string(eps)                        \
            + "  (" __FILE__ ":" + std::to_string(__LINE__) + ")"); \
    }} while (0)

// ── Summary (call at end of main) ───────────────────────────
inline void printSummary() {
    int total = g_passed + g_failed;
    std::cout << "\n══════════════════════════════════\n";
    std::cout << "  Results: " << g_passed << "/" << total << " passed";
    if (g_failed) std::cout << "  (" << g_failed << " FAILED)";
    std::cout << "\n══════════════════════════════════\n";
}
