#include <stdio.h>
#include "order_book.h"

int main(void)
{
    OrderBook book;
    book_init(&book);

    // ── Build initial book ──────────────────────────────────────────────────
    book_add(&book, 101.00,  5, 'A');
    book_add(&book, 101.00, 12, 'A');   // aggregates → 17
    book_add(&book, 101.00,  8, 'A');   // aggregates → 25
    book_add(&book, 102.50, 30, 'A');

    book_add(&book, 100.00, 20, 'B');
    book_add(&book, 100.00, 10, 'B');   // aggregates → 30
    book_add(&book,  99.00, 15, 'B');

    book_print(&book);
    book_stats_print(&book);

    // ── Cancel ─────────────────────────────────────────────────────────────
    printf("Cancelling 12 units from ask @ $101.00...\n");
    book_cancel(&book, 101.00, 12, 'A');
    book_print(&book);
    book_stats_print(&book);

    // ── Aggressive bid crosses the spread ──────────────────────────────────
    printf("Adding aggressive bid @ $101.50 for 20 units...\n");
    book_add(&book, 101.50, 20, 'B');
    book_match(&book);
    book_print(&book);
    book_stats_print(&book);

    // ── Execution report ───────────────────────────────────────────────────
    trade_log_print(&book.log);
    trade_log_save(&book.log, "trades.csv");

    book_free(&book);
    return 0;
}
