/* gamecore/ported/rt/pp_fallback_stub.c — PRODUCTION fallback for pp_call to
 * an address with no C port: a LOUD stub. Never runs ROM code.
 *
 * Prints "STUB: pp_call unported callee LABEL 0xADDR" once per address (via
 * gc_stub_note, the GC_STUB sink) and returns zero in every return register.
 * Set PP_STRICT=1 in the environment to make an unported call fatal. */
#include "pp_rt.h"
#include <stdio.h>
#include <stdlib.h>

#define PP_MAX_SEEN 4096
static u32 g_seen[PP_MAX_SEEN];
static int g_nseen;

PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r;
    (void)sig; (void)n; (void)args;
    memset(&r, 0, sizeof r);
    for (int i = 0; i < g_nseen; i++)
        if (g_seen[i] == addr) return r;
    if (g_nseen < PP_MAX_SEEN) g_seen[g_nseen++] = addr;
    {
        char why[160];
        snprintf(why, sizeof why, "pp_call unported callee %s 0x%08X (returns 0)", label ? label : "?", addr);
        gc_stub_note(__FILE__, __LINE__, why);
        const char *strict = getenv("PP_STRICT");
        if (strict && strict[0] == '1') gc_fatal("PP_STRICT: %s", why);
    }
    return r;
}

void pp_set_ipa_map(u32 addr, const char *map) { (void)addr; (void)map; }
