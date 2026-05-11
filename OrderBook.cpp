#include "OrderBook.h"

#include <algorithm>

bool OrderBook::addOrder(const Order& order) {
    // Resting orders must have valid quantity.
    if (order.quantity <= 0) {
        return false;
    }

    // Resting Market orders do not make sense.
    // Market orders should either fill immediately or cancel.
    if (order.type == OrderType::Market) {
        return false;
    }

    // Resting Limit/IOC orders need valid price.
    // In practice, IOC should not rest either, but addOrder is for resting
    // only.
    if (order.price <= 0) {
        return false;
    }

    // Order IDs must be unique inside this book.
    if (orders_.find(order.orderId) != orders_.end()) {
        return false;
    }

    orders_[order.orderId] = order;
    addToPriceLevel(order);

    return true;
}

std::vector<Trade> OrderBook::processOrder(Order incomingOrder) {
    std::vector<Trade> trades;

    // Basic validation.
    if (incomingOrder.quantity <= 0) {
        return trades;
    }

    // Market orders can have price 0.
    // Limit and IOC orders need a positive limit price.
    if (incomingOrder.type != OrderType::Market && incomingOrder.price <= 0) {
        return trades;
    }

    // Incoming order ID should not already be resting in this book.
    if (orders_.find(incomingOrder.orderId) != orders_.end()) {
        return trades;
    }

    if (incomingOrder.side == Side::Buy) {
        // Incoming buy matches against asks.
        while (incomingOrder.quantity > 0 && canBuyMatch(incomingOrder)) {
            int bestAskPrice = asks_.begin()->first;
            std::deque<int>& orderQueue = asks_.begin()->second;

            int restingOrderId = orderQueue.front();
            Order& restingOrder = orders_[restingOrderId];

            int fillQty =
                std::min(incomingOrder.quantity, restingOrder.quantity);

            // Trade is generated here.
            trades.push_back(
                {incomingOrder.orderId,  // buy order ID
                 restingOrder.orderId,   // sell order ID
                 incomingOrder.symbol,
                 restingOrder.price,  // trade happens at resting order price
                 fillQty});

            incomingOrder.quantity -= fillQty;
            restingOrder.quantity -= fillQty;

            if (restingOrder.quantity == 0) {
                orderQueue.pop_front();
                orders_.erase(restingOrderId);
            }

            if (orderQueue.empty()) {
                asks_.erase(bestAskPrice);
            }
        }

        // If there is leftover quantity:
        //   Limit rests.
        //   IOC cancels.
        //   Market cancels.
        if (incomingOrder.quantity > 0 && shouldRestLeftover(incomingOrder)) {
            addOrder(incomingOrder);
        }
    } else {
        // Incoming sell matches against bids.
        while (incomingOrder.quantity > 0 && canSellMatch(incomingOrder)) {
            int bestBidPrice = bids_.begin()->first;
            std::deque<int>& orderQueue = bids_.begin()->second;

            int restingOrderId = orderQueue.front();
            Order& restingOrder = orders_[restingOrderId];

            int fillQty =
                std::min(incomingOrder.quantity, restingOrder.quantity);

            // Trade is generated here.
            trades.push_back(
                {restingOrder.orderId,   // buy order ID
                 incomingOrder.orderId,  // sell order ID
                 incomingOrder.symbol,
                 restingOrder.price,  // trade happens at resting order price
                 fillQty});

            incomingOrder.quantity -= fillQty;
            restingOrder.quantity -= fillQty;

            if (restingOrder.quantity == 0) {
                orderQueue.pop_front();
                orders_.erase(restingOrderId);
            }

            if (orderQueue.empty()) {
                bids_.erase(bestBidPrice);
            }
        }

        // If there is leftover quantity:
        //   Limit rests.
        //   IOC cancels.
        //   Market cancels.
        if (incomingOrder.quantity > 0 && shouldRestLeftover(incomingOrder)) {
            addOrder(incomingOrder);
        }
    }

    return trades;
}

std::vector<Trade> OrderBook::matchOrder(Order incomingOrder) {
    // For now, matchOrder is just an older name for processOrder.
    return processOrder(incomingOrder);
}

bool OrderBook::cancelOrder(int orderId) {
    auto it = orders_.find(orderId);

    if (it == orders_.end()) {
        return false;
    }

    Order order = it->second;

    removeFromPriceLevel(order);
    orders_.erase(it);

    return true;
}

bool OrderBook::replaceOrder(int orderId, int newPrice, int newQuantity) {
    if (newPrice <= 0 || newQuantity <= 0) {
        return false;
    }

    auto it = orders_.find(orderId);

    if (it == orders_.end()) {
        return false;
    }

    Order oldOrder = it->second;

    // Market orders should not be resting, so replacing a resting order
    // keeps the original type, usually Limit.
    removeFromPriceLevel(oldOrder);

    Order newOrder{oldOrder.orderId, oldOrder.symbol, oldOrder.side,
                   oldOrder.type,    newPrice,        newQuantity};

    orders_[orderId] = newOrder;
    addToPriceLevel(newOrder);

    return true;
}

int OrderBook::bestBid() const {
    if (bids_.empty()) {
        return -1;
    }

    return bids_.begin()->first;
}

int OrderBook::bestAsk() const {
    if (asks_.empty()) {
        return -1;
    }

    return asks_.begin()->first;
}

void OrderBook::printBook() const {
    std::cout << "ASKS (sell side):\n";

    for (const auto& [price, orderIds] : asks_) {
        std::cout << "  Price: " << price
                  << " | Qty: " << askQuantityAtPrice(price) << " | Orders: ";

        for (int orderId : orderIds) {
            std::cout << orderId << " ";
        }

        std::cout << "\n";
    }

    std::cout << "\nBIDS (buy side):\n";

    for (const auto& [price, orderIds] : bids_) {
        std::cout << "  Price: " << price
                  << " | Qty: " << bidQuantityAtPrice(price) << " | Orders: ";

        for (int orderId : orderIds) {
            std::cout << orderId << " ";
        }

        std::cout << "\n";
    }

    std::cout << "\nBest Bid: " << bestBid() << " | Best Ask: " << bestAsk()
              << "\n";
}

void OrderBook::addToPriceLevel(const Order& order) {
    if (order.side == Side::Buy) {
        bids_[order.price].push_back(order.orderId);
    } else {
        asks_[order.price].push_back(order.orderId);
    }
}

void OrderBook::removeFromPriceLevel(const Order& order) {
    if (order.side == Side::Buy) {
        auto levelIt = bids_.find(order.price);

        if (levelIt == bids_.end()) {
            return;
        }

        std::deque<int>& orderQueue = levelIt->second;
        auto orderIt =
            std::find(orderQueue.begin(), orderQueue.end(), order.orderId);

        if (orderIt != orderQueue.end()) {
            orderQueue.erase(orderIt);
        }

        if (orderQueue.empty()) {
            bids_.erase(levelIt);
        }
    } else {
        auto levelIt = asks_.find(order.price);

        if (levelIt == asks_.end()) {
            return;
        }

        std::deque<int>& orderQueue = levelIt->second;
        auto orderIt =
            std::find(orderQueue.begin(), orderQueue.end(), order.orderId);

        if (orderIt != orderQueue.end()) {
            orderQueue.erase(orderIt);
        }

        if (orderQueue.empty()) {
            asks_.erase(levelIt);
        }
    }
}

int OrderBook::bidQuantityAtPrice(int price) const {
    auto levelIt = bids_.find(price);

    if (levelIt == bids_.end()) {
        return 0;
    }

    int total = 0;

    for (int orderId : levelIt->second) {
        auto orderIt = orders_.find(orderId);

        if (orderIt != orders_.end()) {
            total += orderIt->second.quantity;
        }
    }

    return total;
}

int OrderBook::askQuantityAtPrice(int price) const {
    auto levelIt = asks_.find(price);

    if (levelIt == asks_.end()) {
        return 0;
    }

    int total = 0;

    for (int orderId : levelIt->second) {
        auto orderIt = orders_.find(orderId);

        if (orderIt != orders_.end()) {
            total += orderIt->second.quantity;
        }
    }

    return total;
}

bool OrderBook::canBuyMatch(const Order& incomingOrder) const {
    if (asks_.empty()) {
        return false;
    }

    // Market buy ignores price and matches any available ask.
    if (incomingOrder.type == OrderType::Market) {
        return true;
    }

    // Limit/IOC buy can match if best ask <= buy limit price.
    return asks_.begin()->first <= incomingOrder.price;
}

bool OrderBook::canSellMatch(const Order& incomingOrder) const {
    if (bids_.empty()) {
        return false;
    }

    // Market sell ignores price and matches any available bid.
    if (incomingOrder.type == OrderType::Market) {
        return true;
    }

    // Limit/IOC sell can match if best bid >= sell limit price.
    return bids_.begin()->first >= incomingOrder.price;
}

bool OrderBook::shouldRestLeftover(const Order& incomingOrder) const {
    // Only Limit orders rest leftover quantity.
    //
    // IOC leftover cancels.
    // Market leftover cancels.
    return incomingOrder.type == OrderType::Limit;
}