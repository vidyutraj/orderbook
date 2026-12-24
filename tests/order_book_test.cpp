#include <gtest/gtest.h>
#include <stdexcept>
#include <vector>
#include "order_book.hpp"

TEST(OrderBookTest, EmptyBookHasNoBestBidOrAsk) {
    OrderBook book;

    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, BestBidIsHighestBuyPrice) {
    OrderBook book;
    book.add(Order{1, Side::Buy, 100, 10});
    book.add(Order{2, Side::Buy, 101, 10});

    EXPECT_EQ(book.best_bid(), 101);
    EXPECT_FALSE(book.best_ask().has_value());   // buys don't create asks
}

TEST(OrderBookTest, BestAskIsLowestSellPrice) {
    OrderBook book;
    book.add(Order{1, Side::Sell, 105, 10});
    book.add(Order{2, Side::Sell, 103, 10});

    EXPECT_EQ(book.best_ask(), 103);
    EXPECT_FALSE(book.best_bid().has_value());   // sells don't create bids
}

TEST(OrderBookTest, SamePriceOrdersShareOneLevelInArrivalOrder) {
    OrderBook book;
    book.add(Order{7, Side::Buy, 100, 10});
    book.add(Order{3, Side::Buy, 100, 20});
    book.add(Order{5, Side::Buy, 100, 30});
    book.add(Order{9, Side::Buy, 99, 40});       // different level, must not mix in

    // Ids are deliberately not in sorted order, so this checks arrival order,
    // not id order.
    EXPECT_EQ(book.orders_at(Side::Buy, 100), (std::vector<OrderId>{7, 3, 5}));
    EXPECT_EQ(book.orders_at(Side::Buy, 99), (std::vector<OrderId>{9}));
}

TEST(OrderBookTest, OrdersAtEmptyLevelIsEmpty) {
    OrderBook book;
    book.add(Order{1, Side::Buy, 100, 10});

    EXPECT_TRUE(book.orders_at(Side::Buy, 101).empty());   // no such price
    EXPECT_TRUE(book.orders_at(Side::Sell, 100).empty());  // other side
}

TEST(OrderBookTest, RejectsOrderWithNoSide) {
    OrderBook book;

    EXPECT_THROW(book.add(Order{1, Side::None, 100, 10}), std::invalid_argument);
    EXPECT_FALSE(book.best_bid().has_value());   // rejected order left no trace
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, RejectsNonPositiveQuantity) {
    OrderBook book;

    EXPECT_THROW(book.add(Order{1, Side::Buy, 100, 0}), std::invalid_argument);
    EXPECT_THROW(book.add(Order{2, Side::Sell, 100, -5}), std::invalid_argument);
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, BothSidesTrackedIndependently) {
    OrderBook book;
    book.add(Order{1, Side::Buy, 100, 10});
    book.add(Order{2, Side::Sell, 105, 10});
    book.add(Order{3, Side::Buy, 101, 10});
    book.add(Order{4, Side::Sell, 103, 10});

    EXPECT_EQ(book.best_bid(), 101);
    EXPECT_EQ(book.best_ask(), 103);
}

TEST(OrderBookTest, RejectsDuplicateOrderId) {
    OrderBook book;
    book.add(Order{1, Side::Buy, 100, 10});

    // Same id, different side and price: still a duplicate.
    EXPECT_THROW(book.add(Order{1, Side::Sell, 105, 20}), std::invalid_argument);

    // The rejected order left no trace, and the original is untouched.
    EXPECT_FALSE(book.best_ask().has_value());
    EXPECT_EQ(book.best_bid(), 100);
    EXPECT_EQ(book.orders_at(Side::Buy, 100), (std::vector<OrderId>{1}));
}

TEST(OrderBookTest, RejectedInvalidSideDoesNotConsumeId) {
    OrderBook book;

    // Not Buy, Sell or None: must be rejected without recording the id.
    EXPECT_THROW(book.add(Order{1, static_cast<Side>(7), 100, 10}), std::invalid_argument);
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());

    // Id 1 is still free and can be used.
    EXPECT_NO_THROW(book.add(Order{1, Side::Buy, 100, 10}));
    EXPECT_EQ(book.best_bid(), 100);
    EXPECT_EQ(book.orders_at(Side::Buy, 100), (std::vector<OrderId>{1}));
}

TEST(OrderBookTest, CancelRemovesOnlyThatOrder) {
    OrderBook book;
    book.add(Order{7, Side::Buy, 100, 10});
    book.add(Order{3, Side::Buy, 100, 20});
    book.add(Order{5, Side::Buy, 100, 30});

    EXPECT_TRUE(book.cancel(3));   // middle of the queue

    // The others keep their arrival order.
    EXPECT_EQ(book.orders_at(Side::Buy, 100), (std::vector<OrderId>{7, 5}));
}

TEST(OrderBookTest, CancelLastOrderAtBestBidMovesToNextLevel) {
    OrderBook book;
    book.add(Order{1, Side::Buy, 101, 10});
    book.add(Order{2, Side::Buy, 100, 10});

    EXPECT_TRUE(book.cancel(1));
    EXPECT_EQ(book.best_bid(), 100);

    EXPECT_TRUE(book.cancel(2));
    EXPECT_FALSE(book.best_bid().has_value());   // no levels left
}

TEST(OrderBookTest, CancelLastOrderAtBestAskMovesToNextLevel) {
    OrderBook book;
    book.add(Order{1, Side::Sell, 103, 10});
    book.add(Order{2, Side::Sell, 105, 10});

    EXPECT_TRUE(book.cancel(1));
    EXPECT_EQ(book.best_ask(), 105);
}

TEST(OrderBookTest, CancelUnknownIdReturnsFalse) {
    OrderBook book;
    book.add(Order{1, Side::Buy, 100, 10});

    EXPECT_FALSE(book.cancel(99));
    EXPECT_EQ(book.orders_at(Side::Buy, 100), (std::vector<OrderId>{1}));
}

TEST(OrderBookTest, CancelTwiceReturnsFalseSecondTime) {
    OrderBook book;
    book.add(Order{1, Side::Buy, 100, 10});

    EXPECT_TRUE(book.cancel(1));
    EXPECT_FALSE(book.cancel(1));
}

TEST(OrderBookTest, CancelledIdCanBeReused) {
    OrderBook book;
    book.add(Order{5, Side::Buy, 100, 10});
    EXPECT_TRUE(book.cancel(5));

    // Ids only have to be unique among orders currently in the book.
    EXPECT_NO_THROW(book.add(Order{5, Side::Sell, 105, 20}));
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_EQ(book.orders_at(Side::Sell, 105), (std::vector<OrderId>{5}));
}
