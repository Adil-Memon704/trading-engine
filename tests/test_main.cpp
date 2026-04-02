#include "test_runner.h"

// Pull in all test files (each TEST macro self-registers via static init).
#include "test_orderbook.cpp"
#include "test_position.cpp"

int main() {
    std::cout << "\n══════════════════════════════════\n";
    std::cout <<   "  Trading Engine — Unit Tests\n";
    std::cout <<   "══════════════════════════════════\n\n";

    // Tests self-register; main just prints the summary.
    printSummary();
    return (g_failed == 0) ? 0 : 1;
}
