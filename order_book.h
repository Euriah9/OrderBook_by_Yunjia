#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

// Node & Book types
typedef struct Node
{
    double       price;
    int          total_qty;
    int          order_count;
    struct Node *next;
} Node;

typedef struct
{
    Node *bid_head;
    Node *ask_head;
    int   bid_levels;
    int   ask_levels;
} OrderBook;

// Lifecycle
void book_init(OrderBook *book);
void book_free(OrderBook *book);

// Operations
void book_add   (OrderBook *book, double price, int qty, char side);
int  book_cancel(OrderBook *book, double price, int qty, char side);
void book_match (OrderBook *book);

// Display
void book_print(const OrderBook *book);

#endif
