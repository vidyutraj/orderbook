#pragma once
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include "order.hpp"

class OrderBook {
public:
    OrderBook() = default;
    // Not copyable: orders_ holds iterators into this book's own lists, so a
    // copy's iterators would point into the original.
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;

    // Rests the order; no matching yet. Throws std::invalid_argument and
    // leaves the book unchanged if the order is invalid.
    void add(const Order& order) {
        // 1. Validate. Nothing is changed until every check passes.
        if (order.side == Side::None) {
            throw std::invalid_argument("order side is None");
        }
        if (order.quantity <= 0) {
            throw std::invalid_argument("order quantity must be positive");
        }
        if (orders_.contains(order.id)) {
            throw std::invalid_argument("duplicate order id");
        }

        // 2. Add the order to the back of its price level (creating the level
        //    if needed), then record where it lives so cancel can find it.
        // TODO: not safe if memory runs out (std::bad_alloc) partway through:
        // it could leave an empty level, or an order that can't be cancelled.
        if (order.side == Side::Buy) {
            auto& level = bids_[order.price];
            level.push_back(order);
            orders_.emplace(order.id, Locator{order.side, order.price, std::prev(level.end())});
        } else if (order.side == Side::Sell) {
            auto& level = asks_[order.price];
            level.push_back(order);
            orders_.emplace(order.id, Locator{order.side, order.price, std::prev(level.end())});
        } else {
            // Not Buy, Sell or None: a corrupted value such as
            // static_cast<Side>(7).
            throw std::invalid_argument("order side is not a valid Side value");
        }
    }

    // Removes a resting order. Returns false if the id is not in the book.
    // A cancelled id can be used again.
    bool cancel(OrderId id) {
        auto order_it = orders_.find(id);
        if (order_it == orders_.end()) return false;
        const Locator& loc = order_it->second;

        // Erase the level once it is empty, or best_bid/best_ask would
        // report a price with no orders.
        if (loc.side == Side::Buy) {
            auto level = bids_.find(loc.price);
            level->second.erase(loc.it);
            if (level->second.empty()) bids_.erase(level);
        } else {   // add only stores Buy or Sell
            auto level = asks_.find(loc.price);
            level->second.erase(loc.it);
            if (level->second.empty()) asks_.erase(level);
        }

        orders_.erase(order_it);   // last: loc refers into this entry
        return true;
    }

    std::optional<Price> best_bid() const {
        if (bids_.empty()) return std::nullopt;
        return bids_.begin()->first;    // highest, because bids_ sorts descending
    }

    std::optional<Price> best_ask() const {
        if (asks_.empty()) return std::nullopt;
        return asks_.begin()->first;    // lowest, because asks_ sorts ascending
    }
    // Ids of the orders resting at one price level, in arrival order.
    // Empty if there is no such level.
    std::vector<OrderId> orders_at(Side side, Price price) const {
        std::vector<OrderId> ids;
        // bids_ and asks_ are different types (std::greater vs std::less),
        // so each side gets its own branch. Templates can remove this later.
        if (side == Side::Buy) {
            auto it = bids_.find(price);          // find, not []: never creates a level
            if (it == bids_.end()) return {};
            for (const Order& o : it->second) ids.push_back(o.id);
        } else if (side == Side::Sell) {
            auto it = asks_.find(price);
            if (it == asks_.end()) return {};
            for (const Order& o : it->second) ids.push_back(o.id);
        }
        return ids;   // empty for Side::None or an invalid value
    }

private:
    // Bids: highest price first, so begin() is the best bid.
    std::map<Price, std::list<Order>, std::greater<Price>> bids_;
    // Asks: lowest price first (default std::less), so begin() is the best ask.
    std::map<Price, std::list<Order>> asks_;
    // Where a resting order lives. The iterator stays valid until that order
    // is erased, because std::list never moves its elements.
    struct Locator {
        Side side;
        Price price;
        std::list<Order>::iterator it;
    };
    // Every order in the book by id: rejects duplicates, and lets cancel find
    // an order without searching.
    std::unordered_map<OrderId, Locator> orders_;
};
