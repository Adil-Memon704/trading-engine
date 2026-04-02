# Trading Engine — C++17

A lightweight, in-memory trading engine implementing:

- **Task 1** — Order Matching Engine (price-time priority, partial fills)
- **Task 2** — Position & PnL Engine (netQty, avgPrice, realizedPnL, unrealizedPnL)
- **Bonus** — Producer-consumer `CommandQueue` using C++ threads

---

## Project Structure

```
trading_engine/
├── include/
│   ├── Order.h           # Order struct + Side enum
│   ├── Trade.h           # Trade struct (matched fill)
│   ├── OrderBook.h       # OrderBook class declaration
│   ├── PositionEngine.h  # PositionEngine class declaration
│   └── CommandQueue.h    # Thread-safe producer-consumer queue (bonus)
├── src/
│   ├── OrderBook.cpp     # Matching engine implementation
│   ├── PositionEngine.cpp# PnL accounting implementation
│   └── main.cpp          # Interactive CLI driver
├── tests/
│   ├── test_runner.h     # Lightweight test framework (no dependencies)
│   ├── test_orderbook.cpp# 14 OrderBook unit tests
│   ├── test_position.cpp # 15 PositionEngine unit tests
│   └── test_main.cpp     # Test entry point
└── CMakeLists.txt
```

---

## Requirements

- C++17 compiler (GCC 9+, Clang 9+, MSVC 2019+)
- CMake 3.16+

---

## Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

This produces two binaries inside `build/`:

| Binary           | Purpose                        |
|------------------|--------------------------------|
| `trading_engine` | Interactive CLI                |
| `run_tests`      | All unit tests                 |

---

## Run Tests

```bash
./build/run_tests
```

Expected output: **29/29 passed**

Or via CTest:

```bash
cd build && ctest --output-on-failure
```

---

## CLI Usage

Launch the interactive CLI:

```bash
./build/trading_engine
```

Commands are read from stdin, one per line. Lines beginning with `#` are treated as comments.

### Task 1 — Order Book Commands

| Command | Syntax | Description |
|---------|--------|-------------|
| `NEW` | `NEW <id> BUY\|SELL <qty> <price>` | Submit a new order |
| `CANCEL` | `CANCEL <id>` | Cancel an order by ID |
| `MODIFY` | `MODIFY <id> <newPrice> <newQty>` | Modify price/qty (cancel + re-insert) |
| `PRINT` | `PRINT` | Display the current order book |

### Task 2 — Position & PnL Commands

| Command | Syntax | Description |
|---------|--------|-------------|
| `FILL` | `FILL BUY\|SELL <qty> <price>` | Record a trade fill |
| `PRICE` | `PRICE <markPrice>` | Update the mark price |
| `PPRINT` | `PPRINT` | Print position snapshot |

### Other

| Command | Description |
|---------|-------------|
| `QUIT` / `EXIT` | Exit the CLI |

### Example Session

```
NEW 1 BUY  10 100.00
NEW 2 BUY   5  99.00
NEW 3 SELL  7 100.00      # → TRADE buy=1 sell=3 qty=7 price=100.00
PRINT
CANCEL 2
MODIFY 1 101.00 3

FILL BUY  10 100.00
FILL SELL  5 110.00
PRICE 115.00
PPRINT
QUIT
```

You can also pipe a script:

```bash
./build/trading_engine < commands.txt
```

---

## Design Notes

### Order Matching Engine (Task 1)

**Data structures:**

| Structure | Type | Purpose |
|-----------|------|---------|
| `orders_` | `unordered_map<id, Order>` | O(1) lookup / cancel by ID |
| `buyLevels_` | `map<price, deque<id>, greater<>>` | BUY side — highest price iterated first |
| `sellLevels_` | `map<price, deque<id>>` | SELL side — lowest price iterated first |

**Matching rules:**
- A BUY order aggresses the SELL side starting from the lowest available ask.
- A SELL order aggresses the BUY side starting from the highest available bid.
- Within a price level, orders are matched FIFO (time priority).
- Partial fills are supported; unfilled remainder rests in the book.
- `MODIFY` is implemented as cancel + re-insert (order loses time priority on price/qty change — standard exchange behaviour).
- Execution price is always the **resting** order's price (passive side sets the price).

**Complexity:**

| Operation | Time |
|-----------|------|
| `newOrder` (no match) | O(log P) where P = price levels |
| `newOrder` (matching) | O(F · log P) where F = fills |
| `cancelOrder` | O(log P + N) where N = orders at that level |
| `modifyOrder` | O(cancel + newOrder) |
| `print` | O(P + N) |

### Position & PnL Engine (Task 2)

Tracks a single instrument's position across fills.

| Field | Meaning |
|-------|---------|
| `netQty` | Positive = long, negative = short, 0 = flat |
| `avgPrice` | Weighted average cost of the current open position |
| `realizedPnL` | Cumulative PnL from fully or partially closed positions |
| `unrealizedPnL` | `netQty × (markPrice − avgPrice)` — recalculated on every fill and `PRICE` update |

**Accounting cases handled:**

| Scenario | Behaviour |
|----------|-----------|
| Flat → open | Sets netQty and avgPrice |
| Same direction | Weighted-average cost basis update |
| Opposite, partial close | Realize PnL on closed qty; avgPrice of remaining unchanged |
| Opposite, full close | Realize all PnL; position goes flat |
| Reversal | Close entire position (realize PnL), open new position at fill price |

### Bonus — Concurrency (CommandQueue)

`CommandQueue` (see `include/CommandQueue.h`) implements a classic producer-consumer pattern:

- A single background **consumer thread** waits on a `std::condition_variable`.
- Producers call `push(lambda)` from any thread — the lambda is enqueued under a `std::mutex` and the worker is notified.
- `stop()` drains the queue then joins the thread cleanly.
- In `main.cpp`, all order book operations are dispatched through the queue, while `PositionEngine` operations run on the main thread (simulating a separate engine with its own thread affinity).

---

## Running with a Script File

```bash
cat > orders.txt << 'EOF'
# --- Order Book ---
NEW 1 BUY  100 50.00
NEW 2 BUY   50 49.50
NEW 3 SELL  80 50.00
NEW 4 SELL  30 50.50
PRINT
CANCEL 2
MODIFY 4 50.00 30
PRINT

# --- Position ---
FILL BUY  100 50.00
FILL SELL  40 52.00
PRICE 51.50
PPRINT
EOF

./build/trading_engine < orders.txt
```
