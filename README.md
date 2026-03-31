# Aggregated Order Book (C Implementation)

A limit order book written in C, simulating how modern electronic markets organize liquidity and form prices.
This project models Level 2 (L2) market depth, including price-level aggregation, order cancellation, and trade matching.

## Core Features
- Price-Level Aggregation:
    - Automatically merges multiple orders at the same price point into a single node,
      tracking total quantity(`total_qty`) and number of orders(`order_count`).
    - Mimics how exchanges publish L2 order book depth
- Optimized Sorting:
    - Manage dual-sided books: Descending Bids and Ascending Asks.
- Price-Time Priority Matching:
    - Executes trades when Bid Price >= Ask Price
    - Supports partial fills and full fills
- Order Cancellation:
    - Supports removing liquidity from a specific price level
    - Automatically deletes empty levels, and updates level count dynamically.
- Market Depth Visualization:
    - An ASCII terminal interface to display market depth, mimicking a real professional trading terminal.
- Manual memory management:
    - Malloc/free with no leaks (verified with Valgrind)

## Build & run
```
make
./orderbook
```

Requires GCC and Make.

## Project structure
```
order_book.h   — types and public API
order_book.c   — insert, match, cancel logic
display.c      — L2 market depth display
main.c         — demo
Makefile       — build system
```

## Sample output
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
```

## Possible extensions
- Order IDs for individual cancel/replace
- Persistent storage (CSV snapshots)
- Interactive CLI
