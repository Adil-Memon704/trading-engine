#include "PositionEngine.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>

// ============================================================
//  fill() — the core accounting function
//
//  Three cases:
//    1. Flat  → open new position
//    2. Same direction → increase (average-in)
//    3. Opposite direction → reduce / close / reverse
// ============================================================
void PositionEngine::fill(FillSide side, uint64_t qty, double price) {
    int64_t delta = (side == FillSide::BUY) ? static_cast<int64_t>(qty)
                                             : -static_cast<int64_t>(qty);

    if (netQty_ == 0) {
        // ── Case 1: flat → open ──────────────────────────────
        netQty_   = delta;
        avgPrice_ = price;

    } else if ((netQty_ > 0) == (delta > 0)) {
        // ── Case 2: same direction → add to position ─────────
        double totalCost = std::abs(static_cast<double>(netQty_)) * avgPrice_
                         + static_cast<double>(qty) * price;
        netQty_  += delta;
        avgPrice_ = totalCost / std::abs(static_cast<double>(netQty_));

    } else {
        // ── Case 3: opposite direction ───────────────────────
        int64_t absNet   = std::abs(netQty_);
        int64_t absDelta = static_cast<int64_t>(qty);

        if (absDelta <= absNet) {
            // Partial or full close — no reversal.
            if (netQty_ > 0)
                realizedPnL_ += (price - avgPrice_) * static_cast<double>(absDelta);
            else
                realizedPnL_ += (avgPrice_ - price) * static_cast<double>(absDelta);

            netQty_ += delta;
            if (netQty_ == 0) avgPrice_ = 0.0;
            // avgPrice_ of the *remaining* position is unchanged.

        } else {
            // Full close + open new position on the other side.
            if (netQty_ > 0)
                realizedPnL_ += (price - avgPrice_) * static_cast<double>(absNet);
            else
                realizedPnL_ += (avgPrice_ - price) * static_cast<double>(absNet);

            int64_t remainder = absDelta - absNet;
            netQty_   = (side == FillSide::BUY) ? remainder : -remainder;
            avgPrice_ = price;
        }
    }

    recalcUnrealized();
}

void PositionEngine::updateMarkPrice(double markPrice) {
    markPrice_ = markPrice;
    recalcUnrealized();
}

void PositionEngine::recalcUnrealized() {
    if (netQty_ == 0) {
        unrealizedPnL_ = 0.0;
        return;
    }
    // Long:  gain when mark > avg.  Short: gain when mark < avg.
    unrealizedPnL_ = static_cast<double>(netQty_) * (markPrice_ - avgPrice_);
}

void PositionEngine::print() const {
    auto sign = [](double v) -> const char* { return v >= 0 ? "+" : ""; };

    std::cout << "\n╔═══════════════════════════════════╗\n";
    std::cout <<   "║           POSITION                ║\n";
    std::cout <<   "╠═══════════════════════════════════╣\n";
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "║  netQty        : " << std::setw(12) << netQty_
              << "        ║\n";
    std::cout << "║  avgPrice      : " << std::setw(12) << avgPrice_
              << "        ║\n";
    std::cout << "║  markPrice     : " << std::setw(12) << markPrice_
              << "        ║\n";
    std::cout << "║  realizedPnL   : " << sign(realizedPnL_) << std::setw(11) << realizedPnL_
              << "        ║\n";
    std::cout << "║  unrealizedPnL : " << sign(unrealizedPnL_) << std::setw(11) << unrealizedPnL_
              << "        ║\n";
    std::cout << "╚═══════════════════════════════════╝\n\n";
}
