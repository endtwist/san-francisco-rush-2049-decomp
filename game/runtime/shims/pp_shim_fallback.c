/*
 * pp_shim_fallback — production pp_unported_call with the shim table in front of the loud stub.
 *
 * pp_call(addr) goes to a hand port or the registry (pp_registry.c); on a miss to pp_unported_call
 * (this file), which tries the shim table (shims.c); on a miss to pp_stub_unported_call, which is
 * pp_fallback_stub.c compiled with -Dpp_unported_call=pp_stub_unported_call (the unchanged loud
 * stub: prints "STUB: ... pp_call unported callee", returns 0, fatal with PP_STRICT=1). Never ROM
 * code: the validation build keeps pp_fallback_rom.c and does not link this file.
 *
 * ROM: none (C helper)
 */
#include "pp_shims.h"

PPRet pp_stub_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);

static u32 g_unported[256];
static int g_nunported;

int pp_shim_unported_list(u32 *out, int max)
{
    int n = g_nunported < max ? g_nunported : max;
    for (int i = 0; i < n; i++) out[i] = g_unported[i];
    return g_nunported;
}

PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    const PPShim *s = pp_shim_lookup(addr);
    if (s) return pp_shim_invoke(s, n, sig, args);
    pp_shim_unported_calls++;
    {
        int seen = 0;
        for (int i = 0; i < g_nunported; i++) if (g_unported[i] == addr) { seen = 1; break; }
        if (!seen && g_nunported < 256) g_unported[g_nunported++] = addr;
    }
    return pp_stub_unported_call(addr, sig, label, n, args);
}
