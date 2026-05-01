#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include <time.h>

// ─── Node & Book ────────────────────────────────────────────────────────────

typedef struct Node
{
    double       price;
    int          total_qty;
    int          order_count;
    struct Node *next;
} Node;

// ─── Trade Log ──────────────────────────────────────────────────────────────

typedef struct TradeRecord
{
    time_t          timestamp;
    double          price;
    int             qty;
    char            aggressor;      // 'B' or 'A'
    struct TradeRecord *next;
} TradeRecord;

typedef struct
{
    TradeRecord *head;
    TradeRecord *tail;
    int          count;

    // Running VWAP accumulators
    double       vwap_notional;     // sum(price * qty)
    int          vwap_volume;       // sum(qty)
} TradeLog;

// ─── Book Stats ─────────────────────────────────────────────────────────────

typedef struct
{
    double spread;          // best_ask - best_bid
    double mid_price;       // (best_ask + best_bid) / 2
    double imbalance;       // bid_qty / (bid_qty + ask_qty)  [0..1]
    double best_bid;
    double best_ask;
    int    total_bid_qty;
    int    total_ask_qty;
} BookStats;

// ─── Order Book ─────────────────────────────────────────────────────────────

typedef struct
{
    Node    *bid_head;
    Node    *ask_head;
    int      bid_levels;
    int      ask_levels;
    TradeLog log;
} OrderBook;

// ─── Lifecycle ──────────────────────────────────────────────────────────────

void book_init(OrderBook *book);
void book_free(OrderBook *book);

// ─── Operations ─────────────────────────────────────────────────────────────

void book_add   (OrderBook *book, double price, int qty, char side);
int  book_cancel(OrderBook *book, double price, int qty, char side);
void book_match (OrderBook *book);

// ─── Analytics ──────────────────────────────────────────────────────────────

BookStats book_stats(const OrderBook *book);

// ─── Display ────────────────────────────────────────────────────────────────

void book_print      (const OrderBook *book);
void book_stats_print(const OrderBook *book);

// ─── Trade Log ──────────────────────────────────────────────────────────────

void trade_log_init  (TradeLog *tl);
void trade_log_append(TradeLog *tl, double price, int qty, char aggressor);
void trade_log_print (const TradeLog *tl);
int  trade_log_save  (const TradeLog *tl, const char *filename);
void trade_log_free  (TradeLog *tl);

#endif
