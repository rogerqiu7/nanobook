# NanoBook — C++ Electronic Trading System Simulator

NanoBook is a C++ trading-system simulator that models the core components of a simplified low-latency electronic trading stack.

It includes:

- A limit order book
- A matching engine
- Multiple order types
- Multi-symbol support
- Multiple simulated venues
- A feed simulator
- An execution gateway
- Pre-trade risk checks
- A smart order router

The goal of this project is to practice the systems and market-structure concepts used in electronic trading: order books, price-time priority, routing, execution flow, order lifecycle tracking, and risk controls.

---

## Project Overview

At a high level, NanoBook simulates this flow:

```text
FeedSimulator
    ↓
builds fake market liquidity
    ↓
BookManager + OrderBook
    ↓
simulated exchange / venue


ExecutionGateway
    ↓
sends our order
    ↓
RiskEngine
    ↓
SmartOrderRouter
    ↓
chosen venue
    ↓
BookManager + OrderBook
    ↓
matching engine generates trades
    ↓
ExecutionGateway tracks order status
```

In this project, `BookManager` and `OrderBook` act like simplified exchanges or venues. The `ExecutionGateway` sends our orders into those venues and tracks what happened.

---

## Core Concepts

### Order Book

The order book stores buy and sell interest for each symbol.

Example:

```text
AAPL asks:
100 -> sell 50
101 -> sell 40

AAPL bids:
99 -> buy 100
```

The order book tracks:

- Best bid: highest buy price
- Best ask: lowest sell price
- Resting orders by price level
- Order IDs and remaining quantities

---

### Matching Engine

The matching engine decides whether an incoming order trades against resting orders.

For a buy order:

```text
Can match if best ask <= buy price
```

For a sell order:

```text
Can match if best bid >= sell price
```

The engine follows simple price-time priority:

```text
Best price first.
If same price, oldest order first.
```

---

### Order Types

NanoBook supports three order types:

| Order Type | Behavior |
|---|---|
| `Limit` | Trades at limit price or better. Leftover quantity rests in the book. |
| `IOC` | Immediate-or-cancel. Trades what it can immediately. Leftover quantity cancels. |
| `Market` | Trades against available liquidity without a limit price. Leftover quantity cancels. |

---

### Feed Simulator

The `FeedSimulator` creates fake market activity.

It can replay a sequence of orders into a venue to build initial market liquidity.

Example:

```cpp
feed.addOrder({1, "AAPL", Side::Sell, OrderType::Limit, 100, 50});
feed.addOrder({2, "AAPL", Side::Sell, OrderType::Limit, 101, 40});
feed.replay(nyse);
```

This means:

```text
Other market participants placed sell orders into the fake NYSE venue.
```

---

### Execution Gateway

The `ExecutionGateway` represents our system sending orders to a venue.

It does not do the matching itself. Instead, it:

1. Accepts our order
2. Checks for duplicate order IDs
3. Runs risk checks
4. Uses the smart order router to choose a venue
5. Sends the order to that venue
6. Receives trades back
7. Tracks order status

Example statuses:

- `Filled`
- `PartiallyFilled`
- `Resting`
- `Rejected`
- `Canceled`
- `PartiallyFilledCanceled`
- `NoVenue`

---

### Risk Engine

The `RiskEngine` performs pre-trade checks before an order reaches the venue.

It currently checks:

- Max quantity
- Max notional value
- Invalid price
- Invalid quantity
- Empty symbol
- Kill switch

If risk rejects the order, the order never reaches the exchange simulator.

---

### Smart Order Router

The `SmartOrderRouter` chooses which venue receives the order.

Simple routing logic:

```text
Buy order:
    choose venue with lowest best ask

Sell order:
    choose venue with highest best bid
```

Example:

```text
NYSE best ask:   100
NASDAQ best ask:  99

Buy order routes to NASDAQ.
```

---

## Project Structure

```text
nanoBook/
├── main.cpp
├── OrderBook.h
├── OrderBook.cpp
├── BookManager.h
├── BookManager.cpp
├── FeedSimulator.h
├── FeedSimulator.cpp
├── ExecutionGateway.h
├── ExecutionGateway.cpp
├── RiskEngine.h
├── RiskEngine.cpp
├── SmartOrderRouter.h
└── SmartOrderRouter.cpp
```

---

## How to Build and Run

Compile:

```bash
g++ -std=c++17 main.cpp OrderBook.cpp BookManager.cpp FeedSimulator.cpp ExecutionGateway.cpp RiskEngine.cpp SmartOrderRouter.cpp -o main
```

Run:

```bash
./main
```

---

## End-to-End Example 1: Building Fake Venue Liquidity

In `main.cpp`, we create two fake venues:

```cpp
BookManager nyse;
BookManager nasdaq;
```

Then we create separate feeds for each venue:

```cpp
FeedSimulator nyseFeed;
FeedSimulator nasdaqFeed;
```

The NYSE feed creates AAPL sell orders:

```cpp
nyseFeed.addOrder({1, "AAPL", Side::Sell, OrderType::Limit, 100, 50});
nyseFeed.addOrder({2, "AAPL", Side::Sell, OrderType::Limit, 101, 40});
nyseFeed.replay(nyse);
```

After replay, the fake NYSE venue has:

```text
AAPL asks:
100 -> order 1, qty 50
101 -> order 2, qty 40
```

The NASDAQ feed creates different AAPL sell orders:

```cpp
nasdaqFeed.addOrder({10, "AAPL", Side::Sell, OrderType::Limit, 99, 60});
nasdaqFeed.addOrder({11, "AAPL", Side::Sell, OrderType::Limit, 102, 100});
nasdaqFeed.replay(nasdaq);
```

After replay, the fake NASDAQ venue has:

```text
AAPL asks:
99  -> order 10, qty 60
102 -> order 11, qty 100
```

At this point, the system has two separate venues with different liquidity.

---

## End-to-End Example 2: Routing a Buy Order

The venues are registered with the router:

```cpp
router.addVenue("NYSE", nyse);
router.addVenue("NASDAQ", nasdaq);
```

Now we send a buy order through the execution gateway:

```cpp
Order buyOrder {
    1000,
    "AAPL",
    Side::Buy,
    OrderType::Limit,
    100,
    50
};

std::vector<Trade> buyTrades =
    gateway.sendOrderRouted(buyOrder, router, risk);
```

The router compares venues:

```text
NYSE best ask:   100
NASDAQ best ask:  99
```

For a buy order, lower price is better.

So the order routes to NASDAQ.

The matching engine on NASDAQ sees:

```text
Incoming buy:
Buy 50 AAPL @ 100

NASDAQ ask:
Sell 60 AAPL @ 99
```

Since:

```text
99 <= 100
```

the order trades.

Expected trade:

```text
BuyOrder: 1000
SellOrder: 10
Price: 99
Qty: 50
```

The execution gateway records:

```text
Order ID: 1000
Symbol: AAPL
Side: Buy
Type: Limit
Venue: NASDAQ
Original Qty: 50
Filled Qty: 50
Remaining Qty: 0
Status: Filled
```

---

## End-to-End Example 3: Routing a Sell Order

Later, `main.cpp` creates MSFT bids on both venues:

```cpp
nyse.processOrder({200, "MSFT", Side::Buy, OrderType::Limit, 105, 100});
nasdaq.processOrder({201, "MSFT", Side::Buy, OrderType::Limit, 103, 100});
```

Now the venues look like:

```text
NYSE MSFT best bid:   105
NASDAQ MSFT best bid: 103
```

Then we send a sell order:

```cpp
Order sellOrder {
    1001,
    "MSFT",
    Side::Sell,
    OrderType::Limit,
    104,
    50
};

std::vector<Trade> sellTrades =
    gateway.sendOrderRouted(sellOrder, router, risk);
```

For a sell order, higher bid is better.

So the router chooses NYSE.

The matching engine sees:

```text
Incoming sell:
Sell 50 MSFT @ 104

NYSE bid:
Buy 100 MSFT @ 105
```

Since:

```text
105 >= 104
```

the order trades.

Expected trade:

```text
BuyOrder: 200
SellOrder: 1001
Price: 105
Qty: 50
```

The execution gateway records:

```text
Order ID: 1001
Symbol: MSFT
Side: Sell
Type: Limit
Venue: NYSE
Original Qty: 50
Filled Qty: 50
Remaining Qty: 0
Status: Filled
```

---

## End-to-End Example 4: Risk Rejection

Before an order is routed, it passes through the `RiskEngine`.

Example configuration:

```cpp
risk.setMaxQuantity(1'000);
risk.setMaxNotional(200'000);
```

If we send an order that violates those limits, the gateway rejects it before it reaches any venue.

Example:

```cpp
Order badOrder {
    1002,
    "AAPL",
    Side::Buy,
    OrderType::Limit,
    500,
    500
};
```

The notional value is:

```text
500 * 500 = 250,000
```

If max notional is `200,000`, this order is rejected.

The order never reaches the matching engine.

Expected gateway state:

```text
Order ID: 1002
Status: Rejected
Filled Qty: 0
Remaining Qty: 500
```

---

## End-to-End Example 5: Kill Switch

The risk engine also supports a kill switch:

```cpp
risk.enableKillSwitch();
```

Once enabled, all new orders are rejected.

Example:

```cpp
Order killSwitchOrder {
    1003,
    "AAPL",
    Side::Buy,
    OrderType::Limit,
    101,
    10
};
```

Expected behavior:

```text
RiskEngine rejects the order.
ExecutionGateway records status: Rejected.
No venue receives the order.
The order book is unchanged.
```

---

## Key Design Decisions

### `BookManager + OrderBook` simulate venues

In this project, each `BookManager` acts like one fake exchange or venue.

Example:

```cpp
BookManager nyse;
BookManager nasdaq;
```

Each venue maintains its own independent order books.

---

### `FeedSimulator` creates outside market activity

The feed is used to build fake liquidity.

It represents orders from other market participants entering the venue.

---

### `ExecutionGateway` sends our orders

The gateway is used for our own orders.

It sends orders through risk checks and routing, then tracks what happened.

---

### `SmartOrderRouter` chooses venue

The router compares each venue’s best bid/ask and chooses the best one using simple rules.

---

### `RiskEngine` protects the system

Risk checks happen before routing and before the order reaches the fake exchange.

---

## What This Project Demonstrates

This project demonstrates:

- C++ class design across multiple components
- Price-time priority using price levels and order queues
- Order matching logic
- Limit, IOC, and Market order behavior
- Multi-symbol order books
- Multi-venue routing
- Pre-trade risk checks
- Order lifecycle tracking
- Clear separation between feed, exchange, gateway, router, and risk components

---

## Interview Talking Points

A concise explanation:

> I built a C++ electronic trading simulator with a limit order book, matching engine, execution gateway, risk engine, and smart order router. The system supports multiple symbols, multiple venues, Limit/IOC/Market orders, price-time priority, pre-trade risk checks, and order status tracking. I used feed replay to build fake market liquidity, then routed orders across venues using best bid/ask logic.

A more technical explanation:

> The core book stores bid and ask price levels as ordered maps from price to FIFO queues of order IDs. Full order details are stored in an unordered map keyed by order ID. This lets the matching engine enforce best-price-first and FIFO-within-price behavior. The execution gateway sends orders through the risk engine and router, then records filled, partially filled, resting, rejected, or canceled order states based on the trades returned by the selected venue.

---

## Possible Future Improvements

This project is complete as a learning and interview project, but possible future improvements include:

- Loading feed events from CSV files
- Benchmarking throughput and latency
- Adding partial routing across multiple venues
- Adding venue fees
- Adding dark pool simulation
- Adding real network sockets
- Adding unit tests
- Replacing strings with integer symbol IDs
- Reducing allocations in hot paths
