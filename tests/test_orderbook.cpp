#include "test_runner.h"
#include "OrderBook.h"

// ── Task 1: Order Matching Engine ───────────────────────────

TEST(NewBuyOrder_NoSells_RestedInBook) {
    OrderBook book;
    auto trades = book.newOrder({1, Side::BUY, 100.0, 10});
    ASSERT_TRUE(trades.empty());
    ASSERT_TRUE(book.hasOrder(1));
    ASSERT_EQ(book.buyLevels(), 1u);
}

TEST(NewSellOrder_NoMatchingBuy_RestedInBook) {
    OrderBook book;
    auto trades = book.newOrder({1, Side::SELL, 105.0, 5});
    ASSERT_TRUE(trades.empty());
    ASSERT_TRUE(book.hasOrder(1));
    ASSERT_EQ(book.sellLevels(), 1u);
}

TEST(FullMatch_SingleOrderEachSide) {
    OrderBook book;
    book.newOrder({1, Side::BUY,  100.0, 10});
    auto trades = book.newOrder({2, Side::SELL, 100.0, 10});

    ASSERT_EQ(trades.size(), 1u);
    ASSERT_EQ(trades[0].quantity, 10u);
    ASSERT_NEAR(trades[0].price, 100.0, 1e-9);
    ASSERT_EQ(trades[0].buyOrderId,  1u);
    ASSERT_EQ(trades[0].sellOrderId, 2u);

    // Both orders fully consumed.
    ASSERT_FALSE(book.hasOrder(1));
    ASSERT_FALSE(book.hasOrder(2));
    ASSERT_EQ(book.buyLevels(),  0u);
    ASSERT_EQ(book.sellLevels(), 0u);
}

TEST(PartialFill_BuyerLeftOver) {
    OrderBook book;
    book.newOrder({1, Side::BUY, 100.0, 20});
    auto trades = book.newOrder({2, Side::SELL, 100.0, 10});

    ASSERT_EQ(trades.size(), 1u);
    ASSERT_EQ(trades[0].quantity, 10u);

    // Buyer still resting with 10 remaining.
    ASSERT_TRUE(book.hasOrder(1));
    auto o = book.getOrder(1);
    ASSERT_TRUE(o.has_value());
    ASSERT_EQ(o->quantity, 10u);
    ASSERT_FALSE(book.hasOrder(2)); // seller fully consumed
}

TEST(PartialFill_SellerLeftOver) {
    OrderBook book;
    book.newOrder({1, Side::BUY, 100.0, 5});
    auto trades = book.newOrder({2, Side::SELL, 100.0, 15});

    ASSERT_EQ(trades.size(), 1u);
    ASSERT_EQ(trades[0].quantity, 5u);
    ASSERT_FALSE(book.hasOrder(1));
    ASSERT_TRUE(book.hasOrder(2));
    ASSERT_EQ(book.getOrder(2)->quantity, 10u);
}

TEST(PricePriority_BestBuySideMatched) {
    OrderBook book;
    // Two resting buys; SELL should match against higher price first.
    book.newOrder({1, Side::BUY, 99.0, 10});
    book.newOrder({2, Side::BUY, 101.0, 10});

    auto trades = book.newOrder({3, Side::SELL, 98.0, 10});
    ASSERT_EQ(trades.size(), 1u);
    ASSERT_EQ(trades[0].buyOrderId, 2u);      // matched with price=101
    ASSERT_NEAR(trades[0].price, 101.0, 1e-9);
    ASSERT_TRUE(book.hasOrder(1));            // price=99 resting
    ASSERT_FALSE(book.hasOrder(2));
}

TEST(PricePriority_BestSellSideMatched) {
    OrderBook book;
    book.newOrder({1, Side::SELL, 102.0, 10});
    book.newOrder({2, Side::SELL, 100.0, 10});

    auto trades = book.newOrder({3, Side::BUY, 103.0, 10});
    ASSERT_EQ(trades.size(), 1u);
    ASSERT_EQ(trades[0].sellOrderId, 2u);     // matched with price=100
    ASSERT_NEAR(trades[0].price, 100.0, 1e-9);
    ASSERT_TRUE(book.hasOrder(1));
}

TEST(TimePriority_SamePriceEarlierFirst) {
    OrderBook book;
    // Three resting buys at the same price; incoming SELL should hit #1, then #2.
    book.newOrder({1, Side::BUY, 100.0, 5});
    book.newOrder({2, Side::BUY, 100.0, 5});
    book.newOrder({3, Side::BUY, 100.0, 5});

    auto trades = book.newOrder({10, Side::SELL, 100.0, 8});
    ASSERT_EQ(trades.size(), 2u);
    ASSERT_EQ(trades[0].buyOrderId, 1u);
    ASSERT_EQ(trades[0].quantity, 5u);
    ASSERT_EQ(trades[1].buyOrderId, 2u);
    ASSERT_EQ(trades[1].quantity, 3u);

    // Order #2 partially filled, #3 untouched.
    ASSERT_FALSE(book.hasOrder(1));
    ASSERT_TRUE(book.hasOrder(2));
    ASSERT_EQ(book.getOrder(2)->quantity, 2u);
    ASSERT_TRUE(book.hasOrder(3));
}

TEST(CancelExistingOrder) {
    OrderBook book;
    book.newOrder({1, Side::BUY, 100.0, 10});
    ASSERT_TRUE(book.cancelOrder(1));
    ASSERT_FALSE(book.hasOrder(1));
    ASSERT_EQ(book.buyLevels(), 0u);
}

TEST(CancelNonExistentOrder_ReturnsFalse) {
    OrderBook book;
    ASSERT_FALSE(book.cancelOrder(999));
}

TEST(ModifyOrder_PriceChangeTriggersMatch) {
    OrderBook book;
    // Resting sell at 105; buy at 100 won't match.
    book.newOrder({1, Side::SELL, 105.0, 10});
    book.newOrder({2, Side::BUY,  100.0, 10});
    ASSERT_TRUE(book.hasOrder(1));
    ASSERT_TRUE(book.hasOrder(2));

    // Modify sell down to 100 — should now match.
    auto trades = book.modifyOrder(1, 100.0, 10);
    ASSERT_EQ(trades.size(), 1u);
    ASSERT_FALSE(book.hasOrder(1));
    ASSERT_FALSE(book.hasOrder(2));
}

TEST(ModifyNonExistentOrder_NoTrades) {
    OrderBook book;
    auto trades = book.modifyOrder(999, 50.0, 5);
    ASSERT_TRUE(trades.empty());
}

TEST(BuyAboveSellPrice_ImmediacyMatch) {
    OrderBook book;
    book.newOrder({1, Side::SELL, 95.0, 10});
    // Aggressive buy at 100 — should match sell at 95 (resting price).
    auto trades = book.newOrder({2, Side::BUY, 100.0, 10});
    ASSERT_EQ(trades.size(), 1u);
    ASSERT_NEAR(trades[0].price, 95.0, 1e-9); // execution at resting price
}

TEST(MultiLevelSweep) {
    OrderBook book;
    book.newOrder({1, Side::SELL, 100.0, 5});
    book.newOrder({2, Side::SELL, 101.0, 5});
    book.newOrder({3, Side::SELL, 102.0, 5});

    auto trades = book.newOrder({10, Side::BUY, 105.0, 12});
    // Should fill 5@100, 5@101, 2@102 (partial on level 3).
    ASSERT_EQ(trades.size(), 3u);
    ASSERT_EQ(trades[0].quantity, 5u);
    ASSERT_NEAR(trades[0].price, 100.0, 1e-9);
    ASSERT_EQ(trades[1].quantity, 5u);
    ASSERT_NEAR(trades[1].price, 101.0, 1e-9);
    ASSERT_EQ(trades[2].quantity, 2u);
    ASSERT_NEAR(trades[2].price, 102.0, 1e-9);

    // Order 3 partially remaining.
    ASSERT_TRUE(book.hasOrder(3));
    ASSERT_EQ(book.getOrder(3)->quantity, 3u);
    // Buyer fully consumed, no resting buy.
    ASSERT_EQ(book.buyLevels(), 0u);
}
