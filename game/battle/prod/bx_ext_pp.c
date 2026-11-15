/* bx_ext_pp.c — PRODUCTION dispatch for bx_ext_invoke (docs/068): every call
 * the battle code makes into code outside gamecore/battle goes through
 * gamecore/ported's pp_call, i.e. hand port > override/generated port >
 * host shim (docs/060) > loud stub (rt/pp_fallback_stub.c). No battle-local
 * stub remains: an address with no implementation anywhere is reported by
 * pp_fallback_stub.c / counted by pp_shim_unported_calls, and listed by
 * battle/test/prod_check.c at build time.
 *
 * Compiled with BX_ON_PP (memory = gc_rdram via rt/pp_rt.h); included by
 * gamecore/ported/hand/battle_adapters.c. Argument marshalling: the callee's
 * o32 signature comes from its registry entry (pp_lookup / the shim table);
 * a float parameter is in $f12/$f14 only when every earlier parameter is a
 * float, otherwise its bits are in $a0-$a3 / the stack (o32), which is
 * exactly how BxArgs carries them. PPArg's union makes the bits the value. */
#include "../src/bx_ext.h"
#include "pp_rt.h"
#include "../../runtime/shims/pp_shims.h"
#include <stdio.h>

#define BX_MAX_IMPL 128
static struct { u32 addr; bx_ext_impl_fn fn; } g_impl[BX_MAX_IMPL];
static int g_nimpl;

void bx_ext_set_impl(u32 addr, bx_ext_impl_fn fn)
{
    for (int i = 0; i < g_nimpl; i++)
        if (g_impl[i].addr == addr) { g_impl[i].fn = fn; return; }
    if (g_nimpl < BX_MAX_IMPL) { g_impl[g_nimpl].addr = addr; g_impl[g_nimpl].fn = fn; g_nimpl++; }
}

/* Contracts for callees that have no entry in the shared registry/shim table
 * in this build (their ports live in gamecore/wave2/<batch>, not yet merged):
 * the call-site register setup (bx_ext.h). Used only to marshal; the call
 * still goes through pp_call, so a merged port is picked up automatically. */
static const struct { u32 addr; const char *sig; } g_contract[] = {
    { 0x800ADD58u, "iiiiii" },   /* world raycast (from, to, out, radius bits, sp10, sp14) -> i */
    { 0x800AF06Cu, "iiii" },     /* blast effect (pos, a1, scale bits, a3) */
    { 0x800B3F50u, "" },         /* text line height -> i */
    { 0x800B42F0u, "i" },        /* set font size */
    { 0x800B71D4u, "iii" },      /* draw text (s16 x, s16 y, str) */
    { 0x800BE078u, "iiiiiii" },  /* boxed text (x, y, w, h, sp10, sp14, str) */
};

const char *bx_ext_sig(u32 addr)
{
    const PPPortInfo *p = pp_lookup(addr);
    const PPShim *s;
    if (p) return p->sig;
    s = pp_shim_lookup(addr);
    if (s && s->info) return s->info->sig;
    for (unsigned i = 0; i < sizeof g_contract / sizeof g_contract[0]; i++)
        if (g_contract[i].addr == addr) return g_contract[i].sig;
    return NULL;
}

BxRet bx_ext_invoke(u32 addr, const BxArgs *a)
{
    BxRet r = { 0, 0 };
    PPArg args[10];
    const char *sig;
    int n, allf = 1;
    PPRet pr;
    for (int i = 0; i < g_nimpl; i++)
        if (g_impl[i].addr == addr) return g_impl[i].fn(a);
    if (addr == 0x800B4360u) {
        /* 0x800B4360 (decomp "fcvt_wrapper"; its generated port is KFAIL
         * VARARGS): spills a1..a3 and calls fcvt 0x80002CD0(buf, fmt, &a2) —
         * the same callee with the same va_list as libc sprintf 0x80004990,
         * whose host shim (class 'a', docs/060) lays the o32 slots out for
         * fcvt. Our call sites pass buf, fmt and up to two words. */
        PPArg v[4];
        for (int i = 0; i < 4; i++) v[i] = pp_ai(a->a[i]);
        pr = pp_call(0x80004990u, "iiii", "sprintf (via 0x800B4360)", 4, v);
        r.v0 = pr.i;
        return r;
    }
    sig = bx_ext_sig(addr);
    if (!sig) sig = "iiii";             /* unknown: loud stub path reports it */
    n = (int)strlen(sig);
    if (n > 10) n = 10;
    for (int i = 0; i < n; i++) {
        char k = sig[i];
        u32 w;
        if (k == 'd' || k == 'l') { fprintf(stderr, "bx_ext_pp: 64-bit arg in sig %s of 0x%08X\n", sig, addr); pp_fault("bx_ext_pp: unsupported signature", addr); }
        if (k == 'f' && i < 2 && allf) w = i == 0 ? a->f12 : a->f14;
        else w = i < 4 ? a->a[i] : (i - 4 < a->nstk ? a->stk[i - 4] : 0);
        if (k != 'f') allf = 0;
        args[i].k = k;
        args[i].v.i = w;
    }
    pr = pp_call(addr, sig, "battle ext", n, args);
    r.v0 = pr.i;
    memcpy(&r.f0, &pr.f, 4);
    return r;
}
