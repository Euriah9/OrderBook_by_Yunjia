#include <stdio.h>
#include <stdlib.h>
#include "order_book.h"

// ─── Memory ─────────────────────────────────────────────────────────────────

Node *create_node(double price, int qty)
{
    Node *n = malloc(sizeof(Node));
    if (!n) { fprintf(stderr, "Malloc failed.\n"); exit(1); }
    n->price       = price;
    n->total_qty   = qty;
    n->order_count = 1;
    n->next        = NULL;
    return n;
}

void free_list(Node *head)
{
    while (head) { Node *tmp = head->next; free(head); head = tmp; }
}

// ─── Lifecycle ──────────────────────────────────────────────────────────────

void book_init(OrderBook *book)
{
    book->bid_head   = NULL;
    book->ask_head   = NULL;
    book->bid_levels = 0;
    book->ask_levels = 0;
    trade_log_init(&book->log);
}

void book_free(OrderBook *book)
{
    free_list(book->bid_head);
    free_list(book->ask_head);
    book->bid_head = NULL;
    book->ask_head = NULL;
    trade_log_free(&book->log);
}

// ─── Aggregating Insert ──────────────────────────────────────────────────────

typedef int (*CmpFn)(double a, double b);

int higher(double a, double b) { return a > b; }
int lower (double a, double b) { return a < b; }

void agg_insert(Node **head, int *levels, double price, int qty, CmpFn cmp)
{
    if (*head == NULL)
    {
        *head = create_node(price, qty);
        (*levels)++;
        return;
    }

    if (cmp(price, (*head)->price))
    {
        Node *new_node  = create_node(price, qty);
        new_node->next  = *head;
        *head           = new_node;
        (*levels)++;
        return;
    }

    if ((*head)->price == price)
    {
        (*head)->total_qty   += qty;
        (*head)->order_count += 1;
        return;
    }

    Node *cur = *head;
    while (cur->next != NULL)
    {
        if (cur->next->price == price)
        {
            cur->next->total_qty   += qty;
            cur->next->order_count += 1;
            return;
        }
        if (cmp(price, cur->next->price)) break;
        cur = cur->next;
    }

    Node *new_node = create_node(price, qty);
    new_node->next = cur->next;
    cur->next      = new_node;
    (*levels)++;
}

// ─── Public Add ─────────────────────────────────────────────────────────────

void book_add(OrderBook *book, double price, int qty, char side)
{
    if      (side == 'B') agg_insert(&book->bid_head, &book->bid_levels, price, qty, higher);
    else if (side == 'A') agg_insert(&book->ask_head, &book->ask_levels, price, qty, lower);
    else                  printf("Unknown side '%c'\n", side);
}

// ─── Cancel ─────────────────────────────────────────────────────────────────

int book_cancel(OrderBook *book, double price, int qty, char side)
{
    Node **head = (side == 'B') ? &book->bid_head : &book->ask_head;
    int *levels = (side == 'B') ? &book->bid_levels : &book->ask_levels;

    Node *prev = NULL, *cur = *head;
    while (cur != NULL)
    {
        if (cur->price == price)
        {
            if (qty > cur->total_qty)
            {
                printf("Cancel qty exceeds resting qty at %.2f\n", price);
                return 0;
            }
            cur->total_qty   -= qty;
            cur->order_count -= 1;

            if (cur->total_qty == 0)
            {
                if (prev) prev->next = cur->next;
                else      *head      = cur->next;
                free(cur);
                (*levels)--;
            }
            return 1;
        }
        prev = cur;
        cur  = cur->next;
    }
    printf("No level found at price %.2f\n", price);
    return 0;
}

// ─── Matching ────────────────────────────────────────────────────────────────
// Aggressor is whoever crossed the spread; we track it so the trade log
// records which side initiated each fill.

void book_match(OrderBook *book)
{
    while (book->bid_head && book->ask_head &&
           book->bid_head->price >= book->ask_head->price)
    {
        Node *bid = book->bid_head;
        Node *ask = book->ask_head;

        int matched = (bid->total_qty < ask->total_qty)
                      ? bid->total_qty : ask->total_qty;

        // Aggressor is the side whose order arrived last and crossed.
        // A bid price >= ask price means the bid was the aggressor.
        char aggressor = 'B';

        printf("MATCH: %d units @ $%.2f\n", matched, ask->price);
        trade_log_append(&book->log, ask->price, matched, aggressor);

        bid->total_qty -= matched;
        ask->total_qty -= matched;

        if (bid->total_qty == 0) { book->bid_head = bid->next; free(bid); book->bid_levels--; }
        if (ask->total_qty == 0) { book->ask_head = ask->next; free(ask); book->ask_levels--; }
    }
}

// ─── Analytics ──────────────────────────────────────────────────────────────

BookStats book_stats(const OrderBook *book)
{
    BookStats s = {0};

    if (!book->bid_head || !book->ask_head)
        return s;   // book is one-sided or empty

    s.best_bid = book->bid_head->price;
    s.best_ask = book->ask_head->price;
    s.spread   = s.best_ask - s.best_bid;
    s.mid_price = (s.best_ask + s.best_bid) / 2.0;

    // Sweep both sides for total visible qty
    for (Node *n = book->bid_head; n; n = n->next) s.total_bid_qty += n->total_qty;
    for (Node *n = book->ask_head; n; n = n->next) s.total_ask_qty += n->total_qty;

    int total = s.total_bid_qty + s.total_ask_qty;
    s.imbalance = (total > 0) ? (double)s.total_bid_qty / total : 0.5;

    return s;
}
