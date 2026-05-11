#include <iostream>
#include <vector>

#include "BookManager.h"
#include "ExecutionGateway.h"
#include "FeedSimulator.h"
#include "RiskEngine.h"
#include "SmartOrderRouter.h"

void printTrades(const std::vector<Trade>& trades) {
    if (trades.empty()) {
        std::cout << "No trades generated.\n";
        return;
    }

    std::cout << "Trades generated:\n";

    for (const Trade& trade : trades) {
        std::cout << "  Symbol: " << trade.symbol
                  << " | BuyOrder: " << trade.buyOrderId
                  << " | SellOrder: " << trade.sellOrderId
                  << " | Price: " << trade.price << " | Qty: " << trade.quantity
                  << "\n";
    }
}

int main() {
    BookManager nyse;
    BookManager nasdaq;

    FeedSimulator nyseFeed;
    FeedSimulator nasdaqFeed;

    ExecutionGateway gateway;
    RiskEngine risk;
    SmartOrderRouter router;

    risk.setMaxQuantity(1'000);
    risk.setMaxNotional(200'000);

    std::cout << "Build fake NYSE market\n";

    // NYSE has sellers at 100 and 101.
    nyseFeed.addOrder({1, "AAPL", Side::Sell, OrderType::Limit, 100, 50});
    nyseFeed.addOrder({2, "AAPL", Side::Sell, OrderType::Limit, 101, 40});

    nyseFeed.replay(nyse);

    std::cout << "\nBuild fake NASDAQ market\n";

    // NASDAQ has a better ask at 99.
    nasdaqFeed.addOrder({10, "AAPL", Side::Sell, OrderType::Limit, 99, 60});
    nasdaqFeed.addOrder({11, "AAPL", Side::Sell, OrderType::Limit, 102, 100});

    nasdaqFeed.replay(nasdaq);

    std::cout << "\nNYSE state:\n";
    nyse.printBook("AAPL");

    std::cout << "\nNASDAQ state:\n";
    nasdaq.printBook("AAPL");

    // Register both venues with the router.
    router.addVenue("NYSE", nyse);
    router.addVenue("NASDAQ", nasdaq);

    std::cout << "\nSend routed BUY order through ExecutionGateway\n";

    // Buy order should route to NASDAQ because NASDAQ best ask is 99,
    // while NYSE best ask is 100.
    Order buyOrder{1000, "AAPL", Side::Buy, OrderType::Limit, 100, 50};

    std::vector<Trade> buyTrades =
        gateway.sendOrderRouted(buyOrder, router, risk);

    printTrades(buyTrades);
    gateway.printOrderState(1000);

    std::cout << "\nNYSE after routed buy:\n";
    nyse.printBook("AAPL");

    std::cout << "\nNASDAQ after routed buy:\n";
    nasdaq.printBook("AAPL");

    std::cout << "\nBuild bids to test routed SELL order\n";

    // Add buyers to both exchanges.
    // NYSE has better bid at 105.
    // NASDAQ has bid at 103.
    nyse.processOrder({200, "MSFT", Side::Buy, OrderType::Limit, 105, 100});
    nasdaq.processOrder({201, "MSFT", Side::Buy, OrderType::Limit, 103, 100});

    std::cout << "\nNYSE MSFT state:\n";
    nyse.printBook("MSFT");

    std::cout << "\nNASDAQ MSFT state:\n";
    nasdaq.printBook("MSFT");

    std::cout << "\nSend routed SELL order through ExecutionGateway\n";

    // Sell order should route to NYSE because NYSE best bid is 105,
    // while NASDAQ best bid is 103.
    Order sellOrder{1001, "MSFT", Side::Sell, OrderType::Limit, 104, 50};

    std::vector<Trade> sellTrades =
        gateway.sendOrderRouted(sellOrder, router, risk);

    printTrades(sellTrades);
    gateway.printOrderState(1001);

    std::cout << "\nNYSE MSFT after routed sell:\n";
    nyse.printBook("MSFT");

    std::cout << "\nNASDAQ MSFT after routed sell:\n";
    nasdaq.printBook("MSFT");

    std::cout << "\nAll gateway order states:\n";
    gateway.printAllOrderStates();

    return 0;
}