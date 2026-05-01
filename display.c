#include <stdio.h>
#include <stdlib.h>
#include "order_book.h"

// ─── L2 Market Depth ────────────────────────────────────────────────────────

void book_print(const OrderBook *book)
{
    int ask_count = book->ask_levels;
    Node **asks   = malloc(ask_count * sizeof(Node *));
    Node *cur     = book->ask_head;
    for (int i = 0; i < ask_count && cur; i++, cur = cur->next)
        asks[i] = cur;

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║         MARKET DEPTH (L2)            ║\n");
    printf("╠══════════╦══════════╦════════════════╣\n");
    printf("║  QTY     ║  PRICE   ║  ORDERS        ║\n");
    printf("╠══════════╬══════════╬════════════════╣\n");

    for (int i = ask_count - 1; i >= 0; i--)
        printf("║  %-8d║  %-8.2f║  %-3d ASK       ║\n",
               asks[i]->total_qty, asks[i]->price, asks[i]->order_count);

    printf("╠══════════╩══════════╩════════════════╣\n");
    printf("║           --- SPREAD ---             ║\n");
    printf("╠══════════╦══════════╦════════════════╣\n");

    for (Node *n = book->bid_head; n != NULL; n = n->next)
        printf("║  %-8d║  %-8.2f║  %-3d BID       ║\n",
               n->total_qty, n->price, n->order_count);

    printf("╚══════════╩══════════╩════════════════╝\n");
    printf("  %d bid level(s)  |  %d ask level(s)\n\n",
           book->bid_levels, book->ask_levels);

    free(asks);
}

// ─── Analytics Panel ────────────────────────────────────────────────────────
// Renders a spread / mid-price / imbalance summary beneath the book.
// Shows a visual imbalance bar so the balance of buying vs selling pressure
// is immediately readable.

// ROW_W: printable characters between the two border ║ chars.
// The header line has 38 '=' chars, so ROW_W = 38.
#define ROW_W 38

// Print one padded row, left-aligning content and padding to ROW_W.
static void stats_row(const char *content)
{
    printf("║%-*s║\n", ROW_W, content);
}

void book_stats_print(const OrderBook *book)
{
    BookStats s = book_stats(book);
    char buf[64];

    printf("╔══════════════════════════════════════╗\n");
    printf("║           BOOK ANALYTICS             ║\n");
    printf("╠══════════════════════════════════════╣\n");

    if (!book->bid_head || !book->ask_head)
    {
        stats_row("  Book is one-sided - no analytics.");
        printf("╚══════════════════════════════════════╝\n\n");
        return;
    }

    snprintf(buf, sizeof(buf), "  Best Bid : $%.2f",  s.best_bid);  stats_row(buf);
    snprintf(buf, sizeof(buf), "  Best Ask : $%.2f",  s.best_ask);  stats_row(buf);
    snprintf(buf, sizeof(buf), "  Spread   : $%.4f",  s.spread);    stats_row(buf);
    snprintf(buf, sizeof(buf), "  Mid-Price: $%.4f",  s.mid_price); stats_row(buf);

    printf("╠══════════════════════════════════════╣\n");

    snprintf(buf, sizeof(buf), "  Bid Vol  : %d", s.total_bid_qty); stats_row(buf);
    snprintf(buf, sizeof(buf), "  Ask Vol  : %d", s.total_ask_qty); stats_row(buf);

    // Imbalance bar sized to fill ROW_W exactly:
    // "  Imbalance: [################]  99.9%" is 38 chars with BAR_W=16
    #define BAR_W 16
    int filled = (int)(s.imbalance * BAR_W + 0.5);
    char bar[BAR_W + 1];
    for (int i = 0; i < BAR_W; i++) bar[i] = (i < filled) ? '#' : '-';
    bar[BAR_W] = '\0';
    snprintf(buf, sizeof(buf), "  Imbalance: [%s] %4.1f%%", bar, s.imbalance * 100.0);
    stats_row(buf);

    if      (s.imbalance > 0.6) snprintf(buf, sizeof(buf), "  Pressure : BID-HEAVY  ^");
    else if (s.imbalance < 0.4) snprintf(buf, sizeof(buf), "  Pressure : ASK-HEAVY  v");
    else                        snprintf(buf, sizeof(buf), "  Pressure : BALANCED   =");
    stats_row(buf);

    if (book->log.vwap_volume > 0)
    {
        double vwap = book->log.vwap_notional / book->log.vwap_volume;
        printf("╠══════════════════════════════════════╣\n");
        snprintf(buf, sizeof(buf), "  Session VWAP : $%.4f", vwap);
        stats_row(buf);
    }

    printf("╚══════════════════════════════════════╝\n\n");
}
