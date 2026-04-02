#include "test_runner.h"
#include "PositionEngine.h"

static constexpr double EPS = 1e-9;

// ── Task 2: Position & PnL Engine ───────────────────────────

TEST(OpenLong_FlatStart) {
    PositionEngine pe;
    pe.fill(FillSide::BUY, 10, 100.0);
    ASSERT_EQ(pe.netQty(), 10);
    ASSERT_NEAR(pe.avgPrice(), 100.0, EPS);
    ASSERT_NEAR(pe.realizedPnL(), 0.0, EPS);
}

TEST(OpenShort_FlatStart) {
    PositionEngine pe;
    pe.fill(FillSide::SELL, 10, 100.0);
    ASSERT_EQ(pe.netQty(), -10);
    ASSERT_NEAR(pe.avgPrice(), 100.0, EPS);
}

TEST(AddToLong_AvgPriceUpdated) {
    PositionEngine pe;
    pe.fill(FillSide::BUY, 10, 100.0);
    pe.fill(FillSide::BUY, 10, 110.0);
    // avg = (10*100 + 10*110) / 20 = 105
    ASSERT_EQ(pe.netQty(), 20);
    ASSERT_NEAR(pe.avgPrice(), 105.0, EPS);
    ASSERT_NEAR(pe.realizedPnL(), 0.0, EPS);
}

TEST(CloseLong_Profitable) {
    PositionEngine pe;
    pe.fill(FillSide::BUY,  10, 100.0);
    pe.fill(FillSide::SELL, 10, 110.0);
    // Realized = (110-100)*10 = 100
    ASSERT_EQ(pe.netQty(), 0);
    ASSERT_NEAR(pe.avgPrice(), 0.0, EPS);
    ASSERT_NEAR(pe.realizedPnL(), 100.0, EPS);
}

TEST(CloseLong_AtLoss) {
    PositionEngine pe;
    pe.fill(FillSide::BUY,  10, 100.0);
    pe.fill(FillSide::SELL, 10, 90.0);
    ASSERT_NEAR(pe.realizedPnL(), -100.0, EPS);
}

TEST(PartialCloseLong) {
    PositionEngine pe;
    pe.fill(FillSide::BUY,  10, 100.0);
    pe.fill(FillSide::SELL,  4, 120.0);
    // Realized = (120-100)*4 = 80; remaining = 6 @ avgPrice 100
    ASSERT_EQ(pe.netQty(), 6);
    ASSERT_NEAR(pe.avgPrice(), 100.0, EPS);
    ASSERT_NEAR(pe.realizedPnL(), 80.0, EPS);
}

TEST(ReverseLong_ToShort) {
    PositionEngine pe;
    pe.fill(FillSide::BUY,  5, 100.0);
    pe.fill(FillSide::SELL, 8, 110.0);
    // Close 5 @ 110: realized = (110-100)*5 = 50
    // Open short 3 @ 110
    ASSERT_EQ(pe.netQty(), -3);
    ASSERT_NEAR(pe.avgPrice(), 110.0, EPS);
    ASSERT_NEAR(pe.realizedPnL(), 50.0, EPS);
}

TEST(CloseShort_Profitable) {
    PositionEngine pe;
    pe.fill(FillSide::SELL, 10, 100.0);
    pe.fill(FillSide::BUY,  10,  90.0);
    // Short: profit when price falls. Realized = (100-90)*10 = 100
    ASSERT_EQ(pe.netQty(), 0);
    ASSERT_NEAR(pe.realizedPnL(), 100.0, EPS);
}

TEST(CloseShort_AtLoss) {
    PositionEngine pe;
    pe.fill(FillSide::SELL, 10, 100.0);
    pe.fill(FillSide::BUY,  10, 110.0);
    ASSERT_NEAR(pe.realizedPnL(), -100.0, EPS);
}

TEST(ReverseShort_ToLong) {
    PositionEngine pe;
    pe.fill(FillSide::SELL, 5, 100.0);
    pe.fill(FillSide::BUY,  8,  90.0);
    // Close 5 @ 90: realized = (100-90)*5 = 50
    // Open long 3 @ 90
    ASSERT_EQ(pe.netQty(), 3);
    ASSERT_NEAR(pe.avgPrice(), 90.0, EPS);
    ASSERT_NEAR(pe.realizedPnL(), 50.0, EPS);
}

TEST(UnrealizedPnL_Long) {
    PositionEngine pe;
    pe.fill(FillSide::BUY, 10, 100.0);
    pe.updateMarkPrice(115.0);
    // unrealized = 10 * (115 - 100) = 150
    ASSERT_NEAR(pe.unrealizedPnL(), 150.0, EPS);
}

TEST(UnrealizedPnL_Short) {
    PositionEngine pe;
    pe.fill(FillSide::SELL, 10, 100.0);
    pe.updateMarkPrice(90.0);
    // unrealized = -10 * (90 - 100) = +100
    ASSERT_NEAR(pe.unrealizedPnL(), 100.0, EPS);
}

TEST(UnrealizedPnL_ZeroWhenFlat) {
    PositionEngine pe;
    pe.fill(FillSide::BUY,  5, 100.0);
    pe.fill(FillSide::SELL, 5, 110.0);
    pe.updateMarkPrice(200.0); // doesn't matter — flat
    ASSERT_NEAR(pe.unrealizedPnL(), 0.0, EPS);
}

TEST(MarkPriceUpdate_RecalcsUnrealized) {
    PositionEngine pe;
    pe.fill(FillSide::BUY, 10, 100.0);
    pe.updateMarkPrice(100.0);
    ASSERT_NEAR(pe.unrealizedPnL(), 0.0, EPS);
    pe.updateMarkPrice(105.0);
    ASSERT_NEAR(pe.unrealizedPnL(), 50.0, EPS);
    pe.updateMarkPrice(95.0);
    ASSERT_NEAR(pe.unrealizedPnL(), -50.0, EPS);
}

TEST(MultipleFilesAndPriceUpdates) {
    PositionEngine pe;
    pe.fill(FillSide::BUY,  10, 100.0);  // long 10 @ 100
    pe.fill(FillSide::BUY,  10, 120.0);  // long 20 @ avg 110
    pe.updateMarkPrice(115.0);
    // unrealized = 20 * (115 - 110) = 100
    ASSERT_NEAR(pe.unrealizedPnL(), 100.0, EPS);

    pe.fill(FillSide::SELL, 10, 130.0);  // close 10 @ 130; realized = (130-110)*10 = 200
    ASSERT_NEAR(pe.realizedPnL(), 200.0, EPS);
    ASSERT_EQ(pe.netQty(), 10);
    ASSERT_NEAR(pe.avgPrice(), 110.0, EPS);
    pe.updateMarkPrice(115.0);
    // unrealized = 10 * (115 - 110) = 50
    ASSERT_NEAR(pe.unrealizedPnL(), 50.0, EPS);
}
