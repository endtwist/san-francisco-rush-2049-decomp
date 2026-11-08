/* bx_ext_oracle.c — TEST dispatch for bx_ext_invoke: runs the ORIGINAL MIPS
 * callee (resident in the RDRAM dump) in the oracle interpreter on the same
 * memory the decompiled C is mutating. See bx_ext.h. */
#include "../src/bx_ext.h"
#include "mipsi.h"
#include <stdio.h>

MipsCpu *bx_oracle_cpu;      /* set by the harness before running candidate C */
int bx_oracle_faults;

#define BX_MAX_IMPL 128
static struct { u32 addr; bx_ext_impl_fn fn; } g_impl[BX_MAX_IMPL];
static int g_nimpl;

void bx_ext_set_impl(u32 addr, bx_ext_impl_fn fn)
{
    for (int i = 0; i < g_nimpl; i++)
        if (g_impl[i].addr == addr) { g_impl[i].fn = fn; return; }
    if (g_nimpl < BX_MAX_IMPL) { g_impl[g_nimpl].addr = addr; g_impl[g_nimpl].fn = fn; g_nimpl++; }
}

BxRet bx_ext_invoke(u32 addr, const BxArgs *args)
{
    BxRet r = { 0, 0 };
    for (int i = 0; i < g_nimpl; i++)
        if (g_impl[i].addr == addr) return g_impl[i].fn(args);
    MipsCpu *c = bx_oracle_cpu;
    uint64_t save_sp = c->r[29];
    /* fresh frame below the candidate's notional stack */
    uint32_t sp = 0x8083E000u;
    c->r[29] = (uint64_t)(int64_t)(int32_t)sp;
    for (int i = 0; i < 4; i++) c->r[4 + i] = (uint64_t)(int64_t)(int32_t)args->a[i];
    for (int i = 0; i < args->nstk; i++) {
        uint32_t p = (sp + 0x10 + 4 * i) & 0x1FFFFFFF;
        uint32_t v = args->stk[i];
        mipsi_mem[p] = v >> 24; mipsi_mem[p + 1] = v >> 16; mipsi_mem[p + 2] = v >> 8; mipsi_mem[p + 3] = v;
    }
    c->f[12] = args->f12; c->f[14] = args->f14;
    if (mipsi_call(c, addr, 50000000ull) != 0) {
        bx_oracle_faults++;
        fprintf(stderr, "oracle ext 0x%08X fault: %s\n", addr, c->fault_msg);
    }
    r.v0 = (u32)c->r[2];
    r.f0 = c->f[0];
    c->r[29] = save_sp;
    return r;
}
