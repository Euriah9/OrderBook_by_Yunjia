#include <stdio.h>
#include <stdlib.h>
#include "order_book.h"

// Memory Control
Node *create_node(double price, int qty)
{
    Node *n = malloc(sizeof(Node));
    if (!n)
    {
        fprintf(stderr, "Malloc failed.\n");
        exit(1);
    }

    n->price       = price;
    n->total_qty   = qty;
    n->order_count = 1;
    n->next        = NULL;
    return n;
}

void free_list(Node *head)
{
    while (head)
    {
        Node *tmp = head->next;
        free(head);
        head = tmp;
    }
}

void book_init(OrderBook *book)
{
    book->bid_head = NULL;
    book->ask_head = NULL;
    book->bid_levels = 0;
    book->ask_levels = 0;
}

void book_free(OrderBook *book)
{
    free_list(book->bid_head);
    free_list(book->ask_head);
    book->bid_head = NULL;
    book->ask_head = NULL;
}

// Aggregating insert
// Compare function: cmp(a, b) returns 1 when 'a' should come BEFORE 'b'.
typedef int (*CmpFn) (double a, double b);

int higher(double a, double b) { return a > b; }   // for bids
int lower (double a, double b) { return a < b; }   // for asks

void agg_insert(Node **head, int *levels, double price, int qty, CmpFn cmp)
{
    // Empty list: insert
    if (*head == NULL)
    {
        *head = create_node(price, qty);
        (*levels)++;
        return;
    }

    // New best price - prepend
    if (cmp(price, (*head)->price))
    {
        Node *new_node = create_node(price, qty);
        new_node->next = *head;
        *head = new_node;
        (*levels)++;
        return;
    }

    // Exact match at head - aggregate
    if ((*head)->price == price)
    {
        (*head)->total_qty   += qty;
        (*head)->order_count += 1;
        return;
    }

    // Walk: look for existing level or correct insertion point
    Node *cur = *head;
    while (cur->next != NULL)
    {
        if (cur->next->price == price)
        {
            // Found existing level: aggregate in place
            cur->next->total_qty   += qty;
            cur->next->order_count += 1;
            return;
        }
        if (cmp(price, cur->next->price))
        {
            // Correct spot, insert here
            break;
        }
        cur = cur->next;
    }

    // New price level
    Node *new_node = create_node(price, qty);
    new_node->next = cur->next;
    cur->next      = new_node;
    (*levels)++;
}

// Public add
void book_add(OrderBook *book, double price, int qty, char side)
{
    // The buyer who offers the higher price will make the deal faster
    if (side == 'B')
    {
        agg_insert(&book->bid_head, &book->bid_levels, price, qty, higher);
    }
    // The seller who asks the lower price will make the deal faster
    else if (side == 'A')
    {
        agg_insert(&book->ask_head, &book->ask_levels, price, qty, lower);
    }
    else
    {
        printf("Unknown side '%c'\n", side);
    }
}

// Cancel: remove qty from a price level
int book_cancel(OrderBook *book, double price, int qty, char side)
{
    Node **head  =  (side == 'B') ? &book->bid_head : &book->ask_head;
    int *levels  =  (side == 'B') ? &book->bid_levels : &book->ask_levels;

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

            // If fully cancelled: remove the level entirely
            if (cur->total_qty == 0)
            {
                if (prev)
                {
                    prev->next = cur->next;
                }
                else
                {
                    *head = cur->next;
                }

                free(cur);
                (*levels)--;
            }
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("No level found at price %.2f\n", price);
    return 0;
}


// Matching
void book_match(OrderBook *book)
{
    while (book->bid_head && book->ask_head &&
           book->bid_head->price >= book->ask_head->price)
    {
        Node *bid = book->bid_head;
        Node *ask = book->ask_head;

        int matched = bid->total_qty < ask->total_qty
                      ? bid->total_qty : ask->total_qty;

        printf("MATCH: %d units @ $%.2f\n", matched, ask->price);

        bid->total_qty -= matched;
        ask->total_qty -= matched;

        // Remove fully-filled nodes
        if (bid->total_qty == 0)
        {
            book->bid_head = bid->next;
            free(bid);
            book->bid_levels--;
        }
        if (ask->total_qty == 0)
        {
            book->ask_head = ask->next;
            free(ask);
            book->ask_levels--;
        }
    }
}
