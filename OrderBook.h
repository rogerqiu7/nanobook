#pragma once

#include <deque>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

// Buy = someone wants to buy.
// Sell = someone wants to sell.
enum class Side { Buy, Sell };

// Limit = match up to a limit price; leftover rests.
// IOC = Immediate Or Cancel; match up to limit price; leftover cancels.
// Market = match against available liquidity; leftover cancels.
enum class OrderType { Limit, IOC, Market };

// One individual order.
struct Order {
    int orderId;
    std::string symbol;
    Side side;
    OrderType type;
    int price;  // For Market orders, price can be 0 because it is not used.
    int quantity;
};

// A Trade is created when an incoming order matches with a resting order.
struct Trade {
    int buyOrderId;
    int sellOrderId;
    std::string symbol;
    int price;
    int quantity;
};

class OrderBook {
   public:
    // Directly add a resting order without matching.
    // Usually used internally or for testing.
    bool addOrder(const Order& order);

    // Normal incoming-order path.
    //
    // This tries to match first.
    // Then:
    //   Limit leftover rests.
    //   IOC leftover cancels.
    //   Market leftover cancels.
    std::vector<Trade> processOrder(Order incomingOrder);

    // Older name kept as a wrapper for now.
    std::vector<Trade> matchOrder(Order incomingOrder);

    bool cancelOrder(int orderId);
    bool replaceOrder(int orderId, int newPrice, int newQuantity);

    int bestBid() const;
    int bestAsk() const;

    void printBook() const;

   private:
    void addToPriceLevel(const Order& order);
    void removeFromPriceLevel(const Order& order);

    int bidQuantityAtPrice(int price) const;
    int askQuantityAtPrice(int price) const;

    bool canBuyMatch(const Order& incomingOrder) const;
    bool canSellMatch(const Order& incomingOrder) const;
    bool shouldRestLeftover(const Order& incomingOrder) const;

   private:
    // Bids = buy side.
    // price -> queue of order IDs
    // Sorted high to low, so begin() is best bid.
    std::map<int, std::deque<int>, std::greater<int>> bids_;

    // Asks = sell side.
    // price -> queue of order IDs
    // Sorted low to high, so begin() is best ask.
    std::map<int, std::deque<int>> asks_;

    // orderId -> full order details.
    std::unordered_map<int, Order> orders_;
};