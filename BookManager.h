#pragma once

#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "OrderBook.h"

// BookManager owns many OrderBooks.
//
// Each symbol gets its own independent OrderBook.
//
// In our project, one BookManager can represent one venue/exchange.
// Example:
//   nyseExchange
//   nasdaqExchange
class BookManager {
   public:
    // Directly add a resting order to the correct book.
    bool addOrder(const Order& order);

    // Normal incoming-order path.
    std::vector<Trade> processOrder(const Order& order);

    // Older name kept as a wrapper.
    std::vector<Trade> matchOrder(const Order& order);

    bool cancelOrder(const std::string& symbol, int orderId);

    bool replaceOrder(const std::string& symbol, int orderId, int newPrice,
                      int newQuantity);

    // Return best bid for a symbol.
    // If symbol does not exist or has no bid, return -1.
    int bestBid(const std::string& symbol) const;

    // Return best ask for a symbol.
    // If symbol does not exist or has no ask, return -1.
    int bestAsk(const std::string& symbol) const;

    void printBook(const std::string& symbol) const;
    void printAllBooks() const;

   private:
    std::unordered_map<std::string, OrderBook> books_;
};