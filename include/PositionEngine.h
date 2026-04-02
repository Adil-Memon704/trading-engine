#pragma once
#include <cstdint>

enum class FillSide { BUY, SELL };

// ---------------------------------------------------------------------------
// PositionEngine — tracks netQty, avgPrice, realizedPnL, unrealizedPnL
//
// Convention:
//   netQty > 0  =>  long
//   netQty < 0  =>  short
//   netQty == 0 =>  flat
// ---------------------------------------------------------------------------
class PositionEngine {
public:
    // Record a fill (trade execution).
    void fill(FillSide side, uint64_t qty, double price);

    // Update the mark (last / mid) price used for unrealizedPnL.
    void updateMarkPrice(double markPrice);

    // Pretty-print the current position snapshot.
    void print() const;

    // ---- accessors (used by unit tests) ----
    int64_t netQty()        const { return netQty_;        }
    double  avgPrice()      const { return avgPrice_;      }
    double  realizedPnL()   const { return realizedPnL_;   }
    double  unrealizedPnL() const { return unrealizedPnL_; }
    double  markPrice()     const { return markPrice_;     }

private:
    int64_t netQty_        = 0;
    double  avgPrice_      = 0.0;
    double  realizedPnL_   = 0.0;
    double  unrealizedPnL_ = 0.0;
    double  markPrice_     = 0.0;

    void recalcUnrealized();
};
