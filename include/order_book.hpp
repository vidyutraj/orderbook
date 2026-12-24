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
    OrderBook() = default; // making an empty book
    // Not copyable: orders_ holds iterators into this book's own lists, so a
    // copy's iterators would point into the original.
    OrderBook(const OrderBook&) = delete; // making a new book as a copy
    OrderBook& operator=(const OrderBook&) = delete; // copying over an existing book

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

        // 2. Add the order to the back of its price level ([] creates the
        //    level if needed), then record where it lives. end() is one past
        //    the last element, so std::prev(end()) is the order just added.
        // TODO: not all or nothing if memory runs out (std::bad_alloc) partway.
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

    bool cancel(OrderId id) {
        auto found = orders_.find(id); // find returns an iterator to an entry in the map. auto lets compiler work out the long iterator type
        if (found == orders_.end()) {
            return false;
        }
        // found -> first is the OrderId, found -> second is the Locator -> .side, .price, .it
        const Locator& loc = found->second;
        if (loc.side == Side::Buy) {
            auto level_iterator = bids_.find(loc.price);
            auto& list = level_iterator->second;
            list.erase(loc.it); // cancellation of the iterator O(1)
            if (list.empty()) {
                bids_.erase(level_iterator);
            }
        } else {
            auto level_iterator = asks_.find(loc.price);
            auto& list = level_iterator->second;
            list.erase(loc.it); // cancellation of the iterator O(1)
            if (list.empty()) {
                asks_.erase(level_iterator);
            }
        }
        orders_.erase(found);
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

    // struct for locating the order in O(1) time
    struct Locator {
        Side side; // which map
        Price price; // which level 
        std::list<Order>::iterator it; // which node
    };

    // Order mapping in the book, for O(1) cancels
    std::unordered_map<OrderId, Locator> orders_;
};
