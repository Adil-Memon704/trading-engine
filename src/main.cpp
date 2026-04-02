#include "CommandQueue.h"
#include "OrderBook.h"
#include "PositionEngine.h"

#include <iostream>
#include <sstream>
#include <string>

// ---------------------------------------------------------------------------
// CLI format
//
// Task 1 — Order Matching Engine
//   NEW    <id> BUY|SELL <qty> <price>
//   CANCEL <id>
//   MODIFY <id> <newPrice> <newQty>
//   PRINT
//
// Task 2 — Position & PnL Engine
//   FILL   BUY|SELL <qty> <price>
//   PRICE  <markPrice>
//   PPRINT                          (PRINT for position)
//
// QUIT   — exit
// ---------------------------------------------------------------------------

static Side parseSide(const std::string& s) {
    if (s == "BUY")  return Side::BUY;
    if (s == "SELL") return Side::SELL;
    throw std::runtime_error("Unknown side: " + s);
}

static FillSide parseFillSide(const std::string& s) {
    if (s == "BUY")  return FillSide::BUY;
    if (s == "SELL") return FillSide::SELL;
    throw std::runtime_error("Unknown fill side: " + s);
}

int main() {
    OrderBook      book;
    PositionEngine pos;

    // Bonus: wrap book operations in a CommandQueue (producer-consumer).
    CommandQueue cq;
    cq.start();

    std::cout << "Trading Engine CLI\n";
    std::cout << "Commands: NEW, CANCEL, MODIFY, PRINT, FILL, PRICE, PPRINT, QUIT\n\n";

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        try {
            if (cmd == "NEW") {
                uint64_t id, qty;
                std::string sideStr;
                double price;
                iss >> id >> sideStr >> qty >> price;
                Side s = parseSide(sideStr);
                cq.push([&book, id, s, qty, price] {
                    book.newOrder(Order(id, s, price, qty));
                });

            } else if (cmd == "CANCEL") {
                uint64_t id;
                iss >> id;
                cq.push([&book, id] {
                    bool ok = book.cancelOrder(id);
                    std::cout << (ok ? "CANCELLED " : "NOT FOUND ") << id << "\n";
                });

            } else if (cmd == "MODIFY") {
                uint64_t id, newQty;
                double   newPrice;
                iss >> id >> newPrice >> newQty;
                cq.push([&book, id, newPrice, newQty] {
                    book.modifyOrder(id, newPrice, newQty);
                });

            } else if (cmd == "PRINT") {
                cq.push([&book] { book.print(); });

            } else if (cmd == "FILL") {
                std::string sideStr;
                uint64_t qty;
                double price;
                iss >> sideStr >> qty >> price;
                FillSide fs = parseFillSide(sideStr);
                pos.fill(fs, qty, price);

            } else if (cmd == "PRICE") {
                double mp;
                iss >> mp;
                pos.updateMarkPrice(mp);

            } else if (cmd == "PPRINT") {
                pos.print();

            } else if (cmd == "QUIT" || cmd == "EXIT") {
                break;

            } else {
                std::cerr << "Unknown command: " << cmd << "\n";
            }

        } catch (const std::exception& ex) {
            std::cerr << "Error: " << ex.what() << "\n";
        }

        // Small flush so interactive output is immediate.
        std::cout.flush();
    }

    cq.stop();
    return 0;
}
