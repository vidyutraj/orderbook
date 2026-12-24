# Order Book & Matching Engine (C++20)

Vid is building a C++ limit order book and matching engine to prepare for
quant developer roles (new-grad recruiting, Fall 2027) and a Bloomberg
trading-systems team pitch (March 2027). **Learning matters more than speed.**

## Build & test

```
cmake -S . -B build
cmake --build build
./build/tests
```

- AddressSanitizer + UndefinedBehaviorSanitizer are ON by default (`SANITIZE` option).
  Turn off only for benchmarks: `-DSANITIZE=OFF -DCMAKE_BUILD_TYPE=Release`.
- macOS / AppleClang 17. If system headers go missing (`'iostream' file not found`),
  reconfigure with `-DCMAKE_OSX_SYSROOT=$(xcrun --show-sdk-path)`.
- GoogleTest is fetched with FetchContent. New test files must be added to
  `add_executable(tests ...)` in `CMakeLists.txt`.

## Layout

- `include/order.hpp`: `Order`, `Side`, `Price`, `OrderId`, `Quantity`
- `include/order_book.hpp`: `OrderBook` (header-only for now)
- `tests/`: GoogleTest suites (`order_test.cpp`, `order_book_test.cpp`)
- `scratch/`: throwaway experiments (`diag1.cpp`)

## Design decisions (and why)

- **Prices are `int64_t` ticks** (1 tick = $0.01), never `double`: equal prices
  must compare equal. Signed, because some instruments trade negative.
- **`Side` is `enum class : uint8_t` with `None = 0`**, so a forgotten side is
  invalid instead of silently becoming Buy. `None` is rejected when an order enters the book.
- **`Quantity` is signed `int64_t`** so an over-fill goes negative (detectable)
  instead of wrapping. `OrderId` is `uint64_t`.
- **`Order` is plain data** (four numbers, 32 bytes, all fields default to `{}`).
  Keep it that way: no `std::string` or other heap-owning members.
- **Price levels:** `bids_` is `std::map<Price, std::list<Order>, std::greater<Price>>`,
  `asks_` is `std::map<Price, std::list<Order>>`. `begin()` is the best price on each side.
  Each level's list is in arrival order (time priority).
- **Cancel without searching** (O(1) average ID lookup, O(log P) level lookup for P price
  levels, O(1) list erase): `orders_` is `std::unordered_map<OrderId, Locator>`, where
  `Locator = {side, price, std::list<Order>::iterator}`. This relies on list
  iterators staying valid when other elements are inserted or erased.
- **Validate before changing anything.** Invalid orders (side `None`, quantity <= 0,
  duplicate ID) throw `std::invalid_argument` and leave the book unchanged.
  Open question for later: exceptions vs. status codes on the hot path.
- **Empty levels are erased immediately**, so `best_bid()`/`best_ask()` never
  report a price with no orders.
- **`OrderBook` is non-copyable**, because a copy's stored iterators would point
  into the original book's lists.
- **v1 favors simple, correct code.** Do not optimize v1. v2 will benchmark it
  and replace `std::map`/`std::list` with cache-friendly structures (sorted
  vector with the best price at the end, intrusive lists, preallocated pools).

## Status

- [x] Milestone 1: price levels, add, best bid/ask, orders_at, validation (done Dec 24)
- [x] Milestone 2: cancel by ID (done Dec 24)
- [ ] v1: matching with price-time priority, partial fills, trades at the resting
      order's price, and the invariant best bid < best ask after every operation (target Jan 1)
- [ ] After v1: randomized test against a simple reference implementation, then
      benchmarks (v2), then a lock-free SPSC queue + Nasdaq ITCH parser (v3)

## How to help Vid

- **The goal is understanding.** Vid may have you write code, but he must be
  able to explain every line in an interview without help.
- **Routine code** (CMake, test scaffolding, validation, helpers): you may write
  it. Afterward, briefly explain the non-obvious lines and why they're there.
- **Core algorithms** (the matching loop, the lock-free queue, the ITCH parser
  hot path): Vid writes the first attempt. Don't write it for him. Review it like
  a quant dev interviewer (correctness, undefined behavior, performance, design)
  and give hints rather than full solutions unless he asks.
- **Call out new concepts.** If you use something Vid hasn't seen before (for
  example templates, `std::prev`, a deleted copy constructor), name it in one
  line so he can learn it.
- **Tests first** (watch them fail, then make them pass). Everything must pass
  under ASan/UBSan.
- Keep changes small and don't refactor unrelated code.
- Update the Status section when a milestone is done.
