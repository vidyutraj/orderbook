#pragma once

#include <cstdint>

// Buy or sell. An enum class is a distinct type: it can't be silently mixed
// up with a bool or an int. The underlying type is uint8_t, so it takes 1 byte.
// None = 0 on purpose: a default-constructed Side (Side{}) is None, not Buy,
// so a forgotten side is caught by validation instead of silently becoming a buy.
enum class Side : std::uint8_t {
    None = 0,
    Buy,
    Sell,
};

// Price in integer ticks (1 tick = $0.01 here), so $100.25 is stored as 10025.
// Integers are exact: equal prices always compare equal and sorting is reliable.
using Price = std::int64_t;

// Order id: unsigned, since ids are never negative and only count upward.
// 64 bits will not run out (about 1.8e19 values).
using OrderId = std::uint64_t;

// Quantity: signed on purpose. Matching subtracts (remaining = qty - fill).
// With unsigned types, a bug that over-fills would wrap to roughly 4 billion
// (32-bit) or 1.8e19 (64-bit), and that looks like a valid large order.
using Quantity = std::int64_t;

struct Order {
    OrderId  id{}; // 8 byte
    Side     side{}; // 1 byte
    Price    price{};     // in ticks // 8 byte
    Quantity quantity{}; // 8 byte
};