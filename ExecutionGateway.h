#pragma once

#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "BookManager.h"
#include "RiskEngine.h"
#include "SmartOrderRouter.h"

// Tracks what happened to an order after we sent it.
enum class OrderStatus {
    New,
    Rejected,
    Resting,
    PartiallyFilled,
    Filled,
    Canceled,
    PartiallyFilledCanceled,
    NoVenue
};

// Order = request:
//   "Buy 120 AAPL @ 101"
//
// OrderState = result after sending:
//   "Original 120, filled 90, remaining 30, status PartiallyFilled"
struct OrderState {
    int orderId;
    std::string symbol;
    Side side;
    OrderType type;
    int price;
    int originalQuantity;
    int filledQuantity;
    int remainingQuantity;
    OrderStatus status;
    std::string venueName;
};

class ExecutionGateway {
   public:
    // Send directly to one exchange.
    std::vector<Trade> sendOrder(const Order& order, BookManager& exchange,
                                 const RiskEngine& risk);

    // Send using SmartOrderRouter.
    //
    // Gateway asks router:
    //   "Which venue should receive this order?"
    //
    // Then sends order to that chosen venue.
    std::vector<Trade> sendOrderRouted(const Order& order,
                                       SmartOrderRouter& router,
                                       const RiskEngine& risk);

    void printOrderState(int orderId) const;
    void printAllOrderStates() const;

   private:
    int filledQuantityForOrder(int orderId,
                               const std::vector<Trade>& trades) const;

    OrderStatus determineStatus(const Order& order, int filledQuantity) const;

    std::string sideToString(Side side) const;
    std::string orderTypeToString(OrderType type) const;
    std::string statusToString(OrderStatus status) const;

   private:
    std::unordered_map<int, OrderState> orderStates_;
};