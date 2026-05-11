#include "SmartOrderRouter.h"

void SmartOrderRouter::addVenue(const std::string& name, BookManager& venue) {
    venues_[name] = &venue;
}

RouteDecision SmartOrderRouter::chooseVenue(const Order& order) const {
    RouteDecision decision{"", nullptr};

    if (venues_.empty()) {
        return decision;
    }

    if (order.side == Side::Buy) {
        int bestAskSeen = -1;

        for (const auto& [venueName, venue] : venues_) {
            int ask = venue->bestAsk(order.symbol);

            // ask == -1 means this venue has no sellers for this symbol.
            if (ask == -1) {
                continue;
            }

            // For a buy order, lower ask is better.
            if (bestAskSeen == -1 || ask < bestAskSeen) {
                bestAskSeen = ask;
                decision.venueName = venueName;
                decision.venue = venue;
            }
        }
    } else {
        int bestBidSeen = -1;

        for (const auto& [venueName, venue] : venues_) {
            int bid = venue->bestBid(order.symbol);

            // bid == -1 means this venue has no buyers for this symbol.
            if (bid == -1) {
                continue;
            }

            // For a sell order, higher bid is better.
            if (bestBidSeen == -1 || bid > bestBidSeen) {
                bestBidSeen = bid;
                decision.venueName = venueName;
                decision.venue = venue;
            }
        }
    }

    return decision;
}