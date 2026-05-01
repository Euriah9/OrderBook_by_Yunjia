# Aggregated Order Book (C Implementation)

A limit order book written in C, simulating how modern electronic markets organize liquidity and form prices.
This project models Level 2 (L2) market depth, including price-level aggregation, order cancellation, trade matching, real-time analytics, and structured execution reporting.

## Core Features

- **Price-Level Aggregation**
    - Automatically merges multiple orders at the same price point into a single node,
      tracking total quantity (`total_qty`) and number of orders (`order_count`).
    - Mimics how exchanges publish L2 order book depth.

- **Optimized Sorting**
    - Dual-sided book: descending bids, ascending asks.
    - Single-pass sorted insertion — no post-insert reordering needed.

- **Price-Time Priority Matching**
    - Executes trades when Bid Price >= Ask Price.
    - Supports partial fills and full fills.

- **Order Cancellation**
    - Removes liquidity from a specific price level.
    - Automatically deletes empty levels and updates level count dynamically.

- **Book Analytics** *(new)*
    - Computes bid-ask spread, mid-price, and order book imbalance ratio after every state change.
    - Imbalance ratio `bid_qty / (bid_qty + ask_qty)` is a standard signal used in HFT and algorithmic trading.
    - Visual pressure indicator (BID-HEAVY / ASK-HEAVY / BALANCED) rendered as an ASCII bar.

- **Trade Log & Execution Report** *(new)*
    - Every fill is recorded as a structured `TradeRecord` (timestamp, price, qty, aggressor side).
    - Session VWAP (Volume-Weighted Average Price) is maintained incrementally in O(1) per fill.
    - Execution report rendered as a formatted terminal table.
    - `trade_log_save()` exports all fills to a CSV file consumable by any downstream analytics tool.

- **Market Depth Visualization**
    - ASCII terminal interface displaying market depth, mimicking a real professional trading terminal.

- **Manual Memory Management**
    - Malloc/free with no leaks (verified with Valgrind).

## Build & Run

```
make
./orderbook
```

Requires GCC and Make.

## Project Structure

```
order_book.h   — types, structs (Node, OrderBook, BookStats, TradeLog), and public API
order_book.c   — insert, cancel, match, and analytics logic
trade_log.c    — trade record lifecycle, VWAP, CSV export
display.c      — L2 market depth display and analytics panel
main.c         — demo
Makefile       — build system
```

## Sample Output

```
╔══════════════════════════════════════╗
║         MARKET DEPTH (L2)            ║
╠══════════╦══════════╦════════════════╣
║  QTY     ║  PRICE   ║  ORDERS        ║
╠══════════╬══════════╬════════════════╣
║  30      ║  102.50  ║  1   ASK       ║
║  25      ║  101.00  ║  3   ASK       ║
╠══════════╩══════════╩════════════════╣
║           --- SPREAD ---             ║
╠══════════╦══════════╦════════════════╣
║  30      ║  100.00  ║  2   BID       ║
║  15      ║   99.00  ║  1   BID       ║
╚══════════╩══════════╩════════════════╝

╔══════════════════════════════════════╗
║           BOOK ANALYTICS             ║
╠══════════════════════════════════════╣
║  Best Bid : $100.00                  ║
║  Best Ask : $101.00                  ║
║  Spread   : $1.0000                  ║
║  Mid-Price: $100.5000                ║
╠══════════════════════════════════════╣
║  Bid Vol  : 45                       ║
║  Ask Vol  : 55                       ║
║  Imbalance: [#######---------] 45.0% ║
║  Pressure : BALANCED   =             ║
╚══════════════════════════════════════╝

╔═══════════════════════════════════════════════════════╗
║                EXECUTION REPORT                       ║
╠══════════════╦══════════╦══════════╦══════════════════╣
║  TIMESTAMP   ║  PRICE   ║  QTY     ║  AGGRESSOR       ║
╠══════════════╬══════════╬══════════╬══════════════════╣
║  14:32:07    ║  101.00  ║  13      ║  B  AGGRESSOR    ║
╠══════════════╩══════════╩══════════╩══════════════════╣
║  Trades: 1   Total Vol: 13   VWAP: $101.0000          ║
╚═══════════════════════════════════════════════════════╝
```

## Possible Extensions

- Order IDs for individual cancel/replace
- Interactive CLI (ncurses-based live book view)
- Simulated order flow replay from CSV input
