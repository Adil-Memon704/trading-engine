#pragma once
#include <cstdint>
#include <sstream>
#include <string>

struct Trade {
    uint64_t buyOrderId;
    uint64_t sellOrderId;
    double   price;
    uint64_t quantity;

    std::string toString() const {
        std::ostringstream oss;
        oss << "TRADE  buy=" << buyOrderId
            << "  sell=" << sellOrderId
            << "  qty="  << quantity
            << "  price=" << std::fixed;
        oss.precision(2);
        oss << price;
        return oss.str();
    }
};
