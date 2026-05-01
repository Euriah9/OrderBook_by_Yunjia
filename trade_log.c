#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "order_book.h"

// ─── Lifecycle ──────────────────────────────────────────────────────────────

void trade_log_init(TradeLog *tl)
{
    tl->head          = NULL;
    tl->tail          = NULL;
    tl->count         = 0;
    tl->vwap_notional = 0.0;
    tl->vwap_volume   = 0;
}

void trade_log_free(TradeLog *tl)
{
    TradeRecord *cur = tl->head;
    while (cur)
    {
        TradeRecord *tmp = cur->next;
        free(cur);
        cur = tmp;
    }
    tl->head  = NULL;
    tl->tail  = NULL;
    tl->count = 0;
}

// ─── Append ─────────────────────────────────────────────────────────────────

void trade_log_append(TradeLog *tl, double price, int qty, char aggressor)
{
    TradeRecord *r = malloc(sizeof(TradeRecord));
    if (!r) { fprintf(stderr, "Malloc failed (trade log).\n"); exit(1); }

    r->timestamp = time(NULL);
    r->price     = price;
    r->qty       = qty;
    r->aggressor = aggressor;
    r->next      = NULL;

    if (tl->tail) tl->tail->next = r;
    else          tl->head       = r;
    tl->tail = r;
    tl->count++;

    // Update running VWAP accumulators
    tl->vwap_notional += price * qty;
    tl->vwap_volume   += qty;
}

// ─── Print ──────────────────────────────────────────────────────────────────

// Column inner widths (chars between the ║ dividers, including spaces):
//
//   ║  TIMESTAMP   ║  PRICE   ║  QTY     ║  AGGRESSOR     ║
//   |<----C1=14--->|<--C2=10->|<--C3=10->|<----C4=18----->|
//
// Outer box width = C1 + C2 + C3 + C4 + 3 inner dividers = 14+10+10+18+3 = 55
// Count the '═' chars in the header row to confirm: 14+10+10+18+3 = 55.
// log_row() spans the full inner width (55) for single-column summary lines.

#define LOG_C1      14
#define LOG_C2      10
#define LOG_C3      10
#define LOG_C4      18
#define LOG_ROW_W   (LOG_C1 + 1 + LOG_C2 + 1 + LOG_C3 + 1 + LOG_C4)  // 55

static void log_row(const char *content)
{
    printf("║%-*s║\n", LOG_ROW_W, content);
}

void trade_log_print(const TradeLog *tl)
{
    char buf[128];

    // Header — count chars manually: 14+1+10+1+10+1+18 = 55 '═' between corners.
    printf("\n╔═══════════════════════════════════════════════════════╗\n");
    printf(  "║                EXECUTION REPORT                       ║\n");
    printf(  "╠══════════════╦══════════╦══════════╦══════════════════╣\n");
    printf(  "║  TIMESTAMP   ║  PRICE   ║  QTY     ║  AGGRESSOR       ║\n");
    printf(  "╠══════════════╬══════════╬══════════╬══════════════════╣\n");

    if (tl->count == 0)
        log_row("  No trades recorded.");

    for (TradeRecord *r = tl->head; r != NULL; r = r->next)
    {
        struct tm *t = localtime(&r->timestamp);
        char ts[16];
        strftime(ts, sizeof(ts), "%H:%M:%S", t);

        // Each snprintf fills exactly its column width via %-*s below.
        // We just build the value string; %-*s handles the right-padding.
        char c1[32], c2[32], c3[32], c4[32];
        snprintf(c1, sizeof(c1), "  %s",      ts);           // "  HH:MM:SS"   ≤14
        snprintf(c2, sizeof(c2), "  %.2f",    r->price);     // "  101.00"     ≤10
        snprintf(c3, sizeof(c3), "  %d",      r->qty);       // "  13"         ≤10
        snprintf(c4, sizeof(c4), "  %c  AGGRESSOR", r->aggressor); // "  B  AGGRESSOR" ≤18

        printf("║%-*s║%-*s║%-*s║%-*s║\n",
               LOG_C1, c1,
               LOG_C2, c2,
               LOG_C3, c3,
               LOG_C4, c4);
    }

    printf("╠══════════════╩══════════╩══════════╩══════════════════╣\n");

    if (tl->vwap_volume > 0)
    {
        double vwap = tl->vwap_notional / tl->vwap_volume;
        snprintf(buf, sizeof(buf), "  Trades: %d   Total Vol: %d   VWAP: $%.4f",
                 tl->count, tl->vwap_volume, vwap);
    }
    else
        snprintf(buf, sizeof(buf), "  Trades: 0");

    log_row(buf);
    printf("╚═══════════════════════════════════════════════════════╝\n\n");
}

// ─── Save to CSV ────────────────────────────────────────────────────────────

int trade_log_save(const TradeLog *tl, const char *filename)
{
    FILE *fp = fopen(filename, "w");
    if (!fp)
    {
        fprintf(stderr, "Cannot open %s for writing.\n", filename);
        return 0;
    }

    fprintf(fp, "timestamp,price,qty,aggressor\n");

    for (TradeRecord *r = tl->head; r != NULL; r = r->next)
    {
        struct tm *t = localtime(&r->timestamp);
        char ts[32];
        strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%S", t);
        fprintf(fp, "%s,%.2f,%d,%c\n", ts, r->price, r->qty, r->aggressor);
    }

    fclose(fp);
    printf("Trade log saved to '%s'.\n", filename);
    return 1;
}
