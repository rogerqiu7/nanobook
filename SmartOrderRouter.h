#pragma once

#include <iostream>
#include <string>
#include <unordered_map>

#include "BookManager.h"

// Result of a routing decision.
//
// Example:
//   route.venueName = "NASDAQ"
//   route.venue = pointer to NASDAQ BookManager
struct RouteDecision {
    std::string venueName;
    BookManager* venue;
};

// SmartOrderRouter chooses which venue/exchange should receive an order.
//
// Simple first version:
//
// For Buy orders:
//   choose venue with lowest best ask.
//
// For Sell orders:
//   choose venue with highest best bid.
class SmartOrderRouter {
   public:
    // Register a venue.
    //
    // Example:
    //   router.addVenue("NYSE", nyseExchange);
    //   router.addVenue("NASDAQ", nasdaqExchange);
    void addVenue(const std::string& name, BookManager& venue);

    // Choose best venue for this order.
    RouteDecision chooseVenue(const Order& order) const;

   private:
    std::unordered_map<std::string, BookManager*> venues_;
};