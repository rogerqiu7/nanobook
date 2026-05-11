#include "RiskEngine.h"

bool RiskEngine::validate(const Order& order) const {
    // Kill switch blocks all orders.
    if (killSwitchEnabled_) {
        return false;
    }

    // Basic sanity checks.
    if (order.orderId <= 0) {
        return false;
    }

    if (order.symbol.empty()) {
        return false;
    }

    if (order.quantity <= 0) {
        return false;
    }

    // Max quantity check.
    if (order.quantity > maxQuantity_) {
        return false;
    }

    // Limit and IOC orders need positive price.
    // Market orders do not use price.
    if (order.type != OrderType::Market && order.price <= 0) {
        return false;
    }

    // Max notional check:
    // notional = price * quantity
    //
    // For now, skip Market orders because price is 0.
    if (order.type != OrderType::Market) {
        int notional = order.price * order.quantity;

        if (notional > maxNotional_) {
            return false;
        }
    }

    return true;
}

void RiskEngine::setMaxQuantity(int maxQuantity) { maxQuantity_ = maxQuantity; }

void RiskEngine::setMaxNotional(int maxNotional) { maxNotional_ = maxNotional; }

void RiskEngine::enableKillSwitch() { killSwitchEnabled_ = true; }

void RiskEngine::disableKillSwitch() { killSwitchEnabled_ = false; }