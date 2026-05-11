#pragma once

#include <vector>

#include "BookManager.h"

// FeedSimulator stores a sequence of incoming orders.
//
// In real life, orders/messages arrive from some external source.
// For now, we manually add orders to this simulator, then replay them.
//
// This makes main.cpp cleaner because main no longer needs to call
// manager.processOrder(...) over and over manually.
class FeedSimulator {
   public:
    // Store one order in the feed.
    void addOrder(const Order& order);

    // Replay all stored orders into the BookManager.
    //
    // Each order is processed in the exact order it was added.
    void replay(BookManager& manager) const;

   private:
    // The fake feed of orders.
    //
    // Example:
    //   orders_[0] = Sell 50 AAPL @ 100
    //   orders_[1] = Buy 120 AAPL @ 101
    std::vector<Order> orders_;
};