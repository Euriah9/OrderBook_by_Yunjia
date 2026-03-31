#include <stdio.h>
#include <stdlib.h>
#include "order_book.h"

// Display
// Collect ask levels into a temp array so we can print them top-to-bottom
void book_print(const OrderBook *book)
{
    // Count ask levels
    int ask_count = book->ask_levels;
    Node **asks   = malloc(ask_count * sizeof(Node *));
    Node *cur     = book->ask_head;
    for (int i = 0; i < ask_count && cur; i++, cur = cur->next)
    {
        asks[i] = cur;
    }

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║         MARKET DEPTH (L2)            ║\n");
    printf("╠══════════╦══════════╦════════════════╣\n");
    printf("║  QTY     ║  PRICE   ║  ORDERS        ║\n");
    printf("╠══════════╬══════════╬════════════════╣\n");

    // Asks: worst to best (reverse order for display)
    for (int i = ask_count - 1; i >= 0; i--)
    {
        printf("║  %-8d║  %-8.2f║  %-3d ASK       ║\n",
            asks[i]->total_qty, asks[i]->price, asks[i]->order_count);

    }
    printf("╠══════════╩══════════╩════════════════╣\n");
    printf("║           --- SPREAD ---             ║\n");
    printf("╠══════════╦══════════╦════════════════╣\n");

    // Bids: best to worst (natural list order)
    for (Node *n = book->bid_head; n != NULL; n = n->next)
    {
        printf("║  %-8d║  %-8.2f║  %-3d BID       ║\n",
               n->total_qty, n->price, n->order_count);
    }

    printf("╚══════════╩══════════╩════════════════╝\n");
    printf("  %d bid level(s)  |  %d ask level(s)\n\n",
           book->bid_levels, book->ask_levels);

    free(asks);
}
