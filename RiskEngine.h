#pragma once

#include <string>

#include "OrderBook.h"

// RiskEngine performs pre-trade checks.
//
// Pre-trade means:
//   before the order is sent to the fake exchange.
//
// If the order fails risk checks, the ExecutionGateway rejects it
// and never sends it to BookManager/OrderBook.
class RiskEngine {
   public:
    // Return true if the order is allowed.
    // Return false if the order should be rejected.
    bool validate(const Order& order) const;

    // Maximum allowed shares/contracts in one order.
    void setMaxQuantity(int maxQuantity);

    // Maximum allowed dollar-like value:
    //   price * quantity
    //
    // For now, market orders skip notional check because price is 0.
    void setMaxNotional(int maxNotional);

    // Emergency stop.
    // When enabled, all new orders are rejected.
    void enableKillSwitch();

    // Allow orders again.
    void disableKillSwitch();

   private:
    int maxQuantity_ = 10000;
    int maxNotional_ = 1000000;
    bool killSwitchEnabled_ = false;
};