#include "BookManager.h"

bool BookManager::addOrder(const Order& order) {
    if (order.symbol.empty()) {
        return false;
    }

    return books_[order.symbol].addOrder(order);
}

std::vector<Trade> BookManager::processOrder(const Order& order) {
    if (order.symbol.empty()) {
        return {};
    }

    return books_[order.symbol].processOrder(order);
}

std::vector<Trade> BookManager::matchOrder(const Order& order) {
    return processOrder(order);
}

bool BookManager::cancelOrder(const std::string& symbol, int orderId) {
    auto it = books_.find(symbol);

    if (it == books_.end()) {
        return false;
    }

    return it->second.cancelOrder(orderId);
}

bool BookManager::replaceOrder(const std::string& symbol, int orderId,
                               int newPrice, int newQuantity) {
    auto it = books_.find(symbol);

    if (it == books_.end()) {
        return false;
    }

    return it->second.replaceOrder(orderId, newPrice, newQuantity);
}

int BookManager::bestBid(const std::string& symbol) const {
    auto it = books_.find(symbol);

    if (it == books_.end()) {
        return -1;
    }

    return it->second.bestBid();
}

int BookManager::bestAsk(const std::string& symbol) const {
    auto it = books_.find(symbol);

    if (it == books_.end()) {
        return -1;
    }

    return it->second.bestAsk();
}

void BookManager::printBook(const std::string& symbol) const {
    auto it = books_.find(symbol);

    if (it == books_.end()) {
        std::cout << "\nNo book found for symbol: " << symbol << "\n";
        return;
    }

    std::cout << "\n========== " << symbol << " ORDER BOOK ==========\n";
    it->second.printBook();
    std::cout << "====================================\n";
}

void BookManager::printAllBooks() const {
    if (books_.empty()) {
        std::cout << "\nNo books available.\n";
        return;
    }

    for (const auto& [symbol, book] : books_) {
        std::cout << "\n========== " << symbol << " ORDER BOOK ==========\n";
        book.printBook();
        std::cout << "====================================\n";
    }
}