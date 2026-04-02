#include "OrderBook.h"
#include <algorithm>
#include <iomanip>
#include <iostream>

// ============================================================
//  Public API
// ============================================================

std::vector<Trade> OrderBook::newOrder(Order order) {
    order.timestamp = clock_++;
    return matchAndInsert(std::move(order));
}

bool OrderBook::cancelOrder(uint64_t orderId) {
    auto it = orders_.find(orderId);
    if (it == orders_.end()) return false;

    const Order& o = it->second;
    removeFromLevel(o.id, o.side, o.price);
    orders_.erase(it);
    return true;
}

std::vector<Trade> OrderBook::modifyOrder(uint64_t orderId,
                                           double newPrice,
                                           uint64_t newQty) {
    auto it = orders_.find(orderId);
    if (it == orders_.end()) return {};

    // Preserve original side; re-stamp with a fresh timestamp (loses priority).
    Order modified(orderId, it->second.side, newPrice, newQty, clock_++);
    cancelOrder(orderId);
    return matchAndInsert(std::move(modified));
}

void OrderBook::print() const {
    std::cout << "\n╔═══════════════════════════════╗\n";
    std::cout <<   "║         ORDER  BOOK           ║\n";
    std::cout <<   "╠══════════════╦════════════════╣\n";
    std::cout <<   "║    Price     ║   Qty (orders) ║\n";
    std::cout <<   "╠══════════════╬════════════════╣\n";

    // Sell levels — display from highest to lowest so the spread is intuitive.
    if (sellLevels_.empty()) {
        std::cout << "║   (no sells) ║                ║\n";
    } else {
        for (auto it = sellLevels_.rbegin(); it != sellLevels_.rend(); ++it) {
            uint64_t totalQty = 0;
            for (uint64_t id : it->second)
                totalQty += orders_.at(id).quantity;

            std::cout << "║ SELL "
                      << std::fixed << std::setprecision(2) << std::setw(8) << it->first
                      << " ║ "
                      << std::setw(6) << totalQty
                      << " (" << it->second.size() << " order"
                      << (it->second.size() == 1 ? "" : "s") << ") ║\n";
        }
    }
    
    std::cout << "╠══════════════╩════════════════╣\n";
    std::cout << "║           SPREAD               ║\n";
    std::cout << "╠══════════════╦════════════════╣\n";

    if (buyLevels_.empty()) {
        std::cout << "║   (no buys)  ║                ║\n";
    } else {
        for (auto it = buyLevels_.begin(); it != buyLevels_.end(); ++it) {
            uint64_t totalQty = 0;
            for (uint64_t id : it->second)
                totalQty += orders_.at(id).quantity;

            std::cout << "║ BUY  "
                      << std::fixed << std::setprecision(2) << std::setw(8) << it->first
                      << " ║ "
                      << std::setw(6) << totalQty
                      << " (" << it->second.size() << " order"
                      << (it->second.size() == 1 ? "" : "s") << ") ║\n";
        }
    }

    std::cout << "╚══════════════╩════════════════╝\n\n";
}

std::optional<Order> OrderBook::getOrder(uint64_t orderId) const {
    auto it = orders_.find(orderId);
    if (it == orders_.end()) return std::nullopt;
    return it->second;
}

// ============================================================
//  Private helpers
// ============================================================

std::vector<Trade> OrderBook::matchAndInsert(Order incoming) {
    std::vector<Trade> trades;

    if (incoming.side == Side::BUY) {
        // Aggress against the SELL side — lowest price first.
        while (incoming.quantity > 0 && !sellLevels_.empty()) {
            auto levelIt = sellLevels_.begin();   // cheapest SELL
            if (levelIt->first > incoming.price) break; // no cross

            auto& queue = levelIt->second;
            while (!queue.empty() && incoming.quantity > 0) {
                uint64_t restingId = queue.front();
                Order&   resting   = orders_.at(restingId);

                uint64_t fill = std::min(incoming.quantity, resting.quantity);

                trades.push_back({incoming.id, resting.id, resting.price, fill});
                std::cout << trades.back().toString() << "\n";

                incoming.quantity -= fill;
                resting.quantity  -= fill;

                if (resting.quantity == 0) {
                    orders_.erase(restingId);
                    queue.pop_front();
                }
            }

            if (queue.empty()) sellLevels_.erase(levelIt);
        }
    } else {
        // SELL — aggress against the BUY side — highest price first.
        while (incoming.quantity > 0 && !buyLevels_.empty()) {
            auto levelIt = buyLevels_.begin();   // richest BUY
            if (levelIt->first < incoming.price) break; // no cross

            auto& queue = levelIt->second;
            while (!queue.empty() && incoming.quantity > 0) {
                uint64_t restingId = queue.front();
                Order&   resting   = orders_.at(restingId);

                uint64_t fill = std::min(incoming.quantity, resting.quantity);

                trades.push_back({resting.id, incoming.id, resting.price, fill});
                std::cout << trades.back().toString() << "\n";

                incoming.quantity -= fill;
                resting.quantity  -= fill;

                if (resting.quantity == 0) {
                    orders_.erase(restingId);
                    queue.pop_front();
                }
            }

            if (queue.empty()) buyLevels_.erase(levelIt);
        }
    }

    // Rest any unfilled quantity.
    if (incoming.quantity > 0) {
        insertResting(incoming);
    }

    return trades;
}

void OrderBook::insertResting(const Order& order) {
    orders_[order.id] = order;
    if (order.side == Side::BUY)
        buyLevels_[order.price].push_back(order.id);
    else
        sellLevels_[order.price].push_back(order.id);
}

void OrderBook::removeFromLevel(uint64_t orderId, Side side, double price) {
    auto remove = [&](auto& levels) {
        auto it = levels.find(price);
        if (it == levels.end()) return;
        auto& dq = it->second;
        dq.erase(std::remove(dq.begin(), dq.end(), orderId), dq.end());
        if (dq.empty()) levels.erase(it);
    };

    if (side == Side::BUY)  remove(buyLevels_);
    else                    remove(sellLevels_);
}
