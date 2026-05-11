#include "ExecutionGateway.h"

std::vector<Trade> ExecutionGateway::sendOrder(const Order& order,
                                               BookManager& exchange,
                                               const RiskEngine& risk) {
    OrderState state{
        order.orderId,    order.symbol,   order.side, order.type,
        order.price,      order.quantity, 0,          order.quantity,
        OrderStatus::New, "DIRECT"};

    if (orderStates_.find(order.orderId) != orderStates_.end()) {
        state.status = OrderStatus::Rejected;
        orderStates_[order.orderId] = state;
        return {};
    }

    if (!risk.validate(order)) {
        state.status = OrderStatus::Rejected;
        orderStates_[order.orderId] = state;
        return {};
    }

    std::vector<Trade> trades = exchange.processOrder(order);

    int filledQty = filledQuantityForOrder(order.orderId, trades);

    state.filledQuantity = filledQty;
    state.remainingQuantity = order.quantity - filledQty;
    state.status = determineStatus(order, filledQty);

    orderStates_[order.orderId] = state;

    return trades;
}

std::vector<Trade> ExecutionGateway::sendOrderRouted(const Order& order,
                                                     SmartOrderRouter& router,
                                                     const RiskEngine& risk) {
    OrderState state{order.orderId,
                     order.symbol,
                     order.side,
                     order.type,
                     order.price,
                     order.quantity,
                     0,
                     order.quantity,
                     OrderStatus::New,
                     ""};

    if (orderStates_.find(order.orderId) != orderStates_.end()) {
        state.status = OrderStatus::Rejected;
        orderStates_[order.orderId] = state;
        return {};
    }

    if (!risk.validate(order)) {
        state.status = OrderStatus::Rejected;
        orderStates_[order.orderId] = state;
        return {};
    }

    RouteDecision route = router.chooseVenue(order);

    if (route.venue == nullptr) {
        state.status = OrderStatus::NoVenue;
        orderStates_[order.orderId] = state;
        return {};
    }

    state.venueName = route.venueName;

    std::cout << "\nExecutionGateway routed order " << order.orderId
              << " to venue " << route.venueName << "\n";

    std::vector<Trade> trades = route.venue->processOrder(order);

    int filledQty = filledQuantityForOrder(order.orderId, trades);

    state.filledQuantity = filledQty;
    state.remainingQuantity = order.quantity - filledQty;
    state.status = determineStatus(order, filledQty);

    orderStates_[order.orderId] = state;

    return trades;
}

void ExecutionGateway::printOrderState(int orderId) const {
    auto it = orderStates_.find(orderId);

    if (it == orderStates_.end()) {
        std::cout << "\nNo order state found for orderId " << orderId << "\n";
        return;
    }

    const OrderState& state = it->second;

    std::cout << "\n========== ORDER STATE ==========\n";
    std::cout << "Order ID: " << state.orderId << "\n";
    std::cout << "Symbol: " << state.symbol << "\n";
    std::cout << "Side: " << sideToString(state.side) << "\n";
    std::cout << "Type: " << orderTypeToString(state.type) << "\n";
    std::cout << "Venue: " << state.venueName << "\n";
    std::cout << "Price: " << state.price << "\n";
    std::cout << "Original Qty: " << state.originalQuantity << "\n";
    std::cout << "Filled Qty: " << state.filledQuantity << "\n";
    std::cout << "Remaining Qty: " << state.remainingQuantity << "\n";
    std::cout << "Status: " << statusToString(state.status) << "\n";
    std::cout << "=================================\n";
}

void ExecutionGateway::printAllOrderStates() const {
    if (orderStates_.empty()) {
        std::cout << "\nNo order states tracked.\n";
        return;
    }

    for (const auto& [orderId, state] : orderStates_) {
        printOrderState(orderId);
    }
}

int ExecutionGateway::filledQuantityForOrder(
    int orderId, const std::vector<Trade>& trades) const {
    int filledQty = 0;

    for (const Trade& trade : trades) {
        if (trade.buyOrderId == orderId || trade.sellOrderId == orderId) {
            filledQty += trade.quantity;
        }
    }

    return filledQty;
}

OrderStatus ExecutionGateway::determineStatus(const Order& order,
                                              int filledQuantity) const {
    int remainingQuantity = order.quantity - filledQuantity;

    if (filledQuantity == order.quantity) {
        return OrderStatus::Filled;
    }

    if (filledQuantity == 0) {
        if (order.type == OrderType::Limit) {
            return OrderStatus::Resting;
        }

        return OrderStatus::Canceled;
    }

    if (remainingQuantity > 0) {
        if (order.type == OrderType::Limit) {
            return OrderStatus::PartiallyFilled;
        }

        return OrderStatus::PartiallyFilledCanceled;
    }

    return OrderStatus::Rejected;
}

std::string ExecutionGateway::sideToString(Side side) const {
    return side == Side::Buy ? "Buy" : "Sell";
}

std::string ExecutionGateway::orderTypeToString(OrderType type) const {
    switch (type) {
        case OrderType::Limit:
            return "Limit";
        case OrderType::IOC:
            return "IOC";
        case OrderType::Market:
            return "Market";
    }

    return "Unknown";
}

std::string ExecutionGateway::statusToString(OrderStatus status) const {
    switch (status) {
        case OrderStatus::New:
            return "New";
        case OrderStatus::Rejected:
            return "Rejected";
        case OrderStatus::Resting:
            return "Resting";
        case OrderStatus::PartiallyFilled:
            return "PartiallyFilled";
        case OrderStatus::Filled:
            return "Filled";
        case OrderStatus::Canceled:
            return "Canceled";
        case OrderStatus::PartiallyFilledCanceled:
            return "PartiallyFilledCanceled";
        case OrderStatus::NoVenue:
            return "NoVenue";
    }

    return "Unknown";
}