#include <gtest/gtest.h>
#include "order.hpp"

TEST(Sanity, BuildWorks) {
    EXPECT_EQ(1 + 1, 2);
}

// Your first real test goes here: construct an Order and check its fields.
static_assert(sizeof(OrderId) == 8);
static_assert(sizeof(Side) == 1);

TEST(OrderTest, StoresAllFields) {
    Order o{42, Side::Sell, 10025, 7};

    EXPECT_EQ(o.id, 42u);
    EXPECT_EQ(o.side, Side::Sell);
    EXPECT_EQ(o.price, 10025);      // $100.25 in ticks
    EXPECT_EQ(o.quantity, 7);
}
TEST(OrderTest, DefaultsToZeroAndNoneSide) {
    Order o;

    EXPECT_EQ(o.id, 0u);
    EXPECT_EQ(o.side, Side::None);
    EXPECT_EQ(o.price, 0);
    EXPECT_EQ(o.quantity, 0);
}
