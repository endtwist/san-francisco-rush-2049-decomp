/*
 * pp_fallback_stub — production fallback for a call to an address with no C port: a loud stub.
 *
 * Never runs ROM code. It prints "STUB: pp_call unported callee LABEL 0xADDR" once per address
 * (through gc_stub_note) and returns zero in every return register; with PP_STRICT=1 in the
 * environment an unported call is fatal. Every call is counted per address for the process
 * (pp_stub_stats) with a separate per-frame window (pp_stub_frame_mark / pp_stub_frame_stats);
 * the stub inventory reads the counts.
 *
 * ROM: none (C helper)
 */
#include "pp_registry.h"
#include <stdio.h>
#include <stdlib.h>

#define PP_MAX_SEEN 4096
static u32 g_seen[PP_MAX_SEEN];
static long g_count[PP_MAX_SEEN];     /* cumulative since process start: never reset */
static long g_mark[PP_MAX_SEEN];      /* g_count at the last pp_stub_frame_mark() */
static const char *g_label[PP_MAX_SEEN];
static int g_nseen;
static int g_quiet = -1;

/* cumulative per-address call counts (addresses in first-hit
 * order). Nothing resets them: a per-frame consumer that reset the totals once
 * hid stubs hit between its windows (game/render/rdl_live.c). */
int pp_stub_stats(u32 *addr, long *count, const char **label, int max)
{
    for (int i = 0; i < g_nseen && i < max; i++) {
        if (addr) addr[i] = g_seen[i];
        if (count) count[i] = g_count[i];
        if (label) label[i] = g_label[i];
    }
    return g_nseen;
}
/* the per-frame view: calls since the last pp_stub_frame_mark(), only the
 * addresses hit in that window */
int pp_stub_frame_stats(u32 *addr, long *count, const char **label, int max)
{
    int n = 0;
    for (int i = 0; i < g_nseen; i++) {
        long d = g_count[i] - g_mark[i];
        if (d <= 0) continue;
        if (n < max) {
            if (addr) addr[n] = g_seen[i];
            if (count) count[n] = d;
            if (label) label[n] = g_label[i];
        }
        n++;
    }
    return n;
}
void pp_stub_frame_mark(void)
{
    for (int i = 0; i < g_nseen; i++) g_mark[i] = g_count[i];
}
/* old name: starts a new per-frame window; the cumulative totals stay */
void pp_stub_stats_reset(void) { pp_stub_frame_mark(); }

PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r;
    (void)sig; (void)n; (void)args;
    memset(&r, 0, sizeof r);
    for (int i = 0; i < g_nseen; i++)
        if (g_seen[i] == addr) { g_count[i]++; return r; }
    if (g_nseen < PP_MAX_SEEN) { g_seen[g_nseen] = addr; g_count[g_nseen] = 1; g_mark[g_nseen] = 0; g_label[g_nseen] = label; g_nseen++; }
    if (g_quiet < 0) { const char *q = getenv("PP_STUB_QUIET"); g_quiet = q && q[0] == '1'; }
    {
        char why[160];
        snprintf(why, sizeof why, "pp_call unported callee %s 0x%08X (returns 0)", label ? label : "?", addr);
        if (!g_quiet) gc_stub_note(__FILE__, __LINE__, why);
        const char *strict = getenv("PP_STRICT");
        if (strict && strict[0] == '1') gc_fatal("PP_STRICT: %s", why);
    }
    return r;
}

void pp_set_ipa_map(u32 addr, const char *map) { (void)addr; (void)map; }
