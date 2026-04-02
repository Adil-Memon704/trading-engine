#pragma once
#include <cstdint>
#include <string>

enum class Side { BUY, SELL };

inline std::string sideToStr(Side s) {
    return s == Side::BUY ? "BUY" : "SELL";
}

struct Order {
    uint64_t id       = 0;
    Side     side     = Side::BUY;
    double   price    = 0.0;
    uint64_t quantity = 0;   // remaining (unfilled) quantity
    uint64_t timestamp = 0;  // monotonic counter — lower = earlier

    Order() = default;
    Order(uint64_t id_, Side side_, double price_, uint64_t qty_, uint64_t ts_ = 0)
        : id(id_), side(side_), price(price_), quantity(qty_), timestamp(ts_) {}
};
