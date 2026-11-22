/*
 * fe_t3 — call glue between translated code, hand ports and external calls.
 *
 * fe_t3_find looks an address up in fe_t3_table (fe_t3_gen.c). fe_t3_call, used by translated code, calls a ROM address: a native port first (when allowed by the filter), then a translated function
 * sharing the register file, otherwise fe_ext with the argument registers packed into an FeCall. fe_t3_enter is the entry from a hand port: it builds a register file from an FeCall, runs the translated
 * function and returns v0 and f0. fe_t3_fatal reports an unsupported situation.
 *
 * ROM: none (C helper)
 */
#include "fe_cpu.h"
#include <stdio.h>

typedef struct { u32 addr; FeT3Fn fn; } FeT3Entry;
extern const FeT3Entry fe_t3_table[];   /* fe_t3_gen.c */

FeT3Fn fe_t3_find(u32 addr)
{
    for (const FeT3Entry *e = fe_t3_table; e->addr; e++)
        if (e->addr == addr) return e->fn;
    return 0;
}

void fe_t3_fatal(u32 pc, const char *why)
{
    fprintf(stderr, "FATAL: T3 code at %08X: %s\n", pc, why);
}

static FeCall regs_to_call(const FeCpu *c)
{
    FeCall k;
    for (int i = 0; i < 4; i++) k.a[i] = c->r[4 + i];
    k.f12 = fe_cf(c, 12); k.f14 = fe_cf(c, 14);
    k.sp = c->r[29];
    return k;
}

void fe_t3_call(FeCpu *c, u32 addr)
{
    const FeNative *n = fe_native_find(addr);
    int allowed = !fe_native_filter || fe_native_filter(addr);
    if (!n && allowed) {
        FeT3Fn t = fe_t3_find(addr);
        if (t) { t(c); return; }          /* shared register file */
    }
    FeCall k = regs_to_call(c);
    u32 saved = fe_mem->sp;
    fe_mem->sp = c->r[29];
    FeRet r = n && allowed ? n->fn(&k) : fe_ext(addr, &k);
    fe_mem->sp = saved;
    c->r[2] = r.v0;
    fe_csf(c, 0, r.f0);
}

FeRet fe_t3_enter(FeT3Fn fn, const FeCall *call)
{
    FeCpu c;
    memset(&c, 0, sizeof c);
    for (int i = 0; i < 4; i++) c.r[4 + i] = call->a[i];
    fe_csf(&c, 12, call->f12); fe_csf(&c, 14, call->f14);
    c.r[29] = call->sp;
    c.r[31] = 0xFFFFFFF0u;
    fn(&c);
    FeRet r; r.v0 = c.r[2]; r.f0 = fe_cf(&c, 0);
    return r;
}
