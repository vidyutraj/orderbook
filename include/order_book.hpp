#pragma once
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <stdexcept>
#include <unordered_set>
#include <vector>
#include "order.hpp"

class OrderBook {
public:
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
        if (ids_.contains(order.id)) {
            throw std::invalid_argument("duplicate order id");
        }

        // 2. Store the order, all or nothing: if anything below throws
        //    (e.g. std::bad_alloc), the book is left exactly as it was.

        // (a) Allocate the order's list node before touching the book.
        //     If this throws, nothing has changed.
        std::list<Order> node{order};

        // (b) Record the id. Inserting one element is all or nothing:
        //     if it throws, ids_ is unchanged.
        auto id_it = ids_.insert(order.id).first;

        try {
            // (c) Find or create the price level. If creating it throws,
            //     the map is unchanged.
            // (d) splice moves the node into the level by relinking
            //     pointers. It never allocates and cannot throw, so a new
            //     level is never left empty.
            if (order.side == Side::Buy) {
                auto& level = bids_[order.price];
                level.splice(level.end(), node);
            } else if (order.side == Side::Sell) {
                auto& level = asks_[order.price];
                level.splice(level.end(), node);
            } else {
                // Not Buy, Sell or None: a corrupted value such as
                // static_cast<Side>(7).
                throw std::invalid_argument("order side is not a valid Side value");
            }
        } catch (...) {
            ids_.erase(id_it);   // undo (b); erase cannot throw
            throw;               // re-throw the original exception
        }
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
    // Ids of orders already in the book, to reject duplicates.
    std::unordered_set<OrderId> ids_;
};
