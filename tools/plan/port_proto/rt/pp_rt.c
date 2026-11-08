/* pp_rt.c — validation-build runtime: pp_mem is mipsi_mem, unported callees
 * run as ROM code in mipsi (identically to the REF run, so a CAND/REF diff
 * isolates the ported function). */
#include "pp_rt.h"
#include "mipsi.h"
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

u8 *pp_mem;
u32 pp_sp;
int pp_prefer_ports = 0;
jmp_buf *pp_fault_jmp;
char pp_fault_msg[200];
int pp_callee_faults;
long pp_rom_calls, pp_port_calls;

void pp_fault(const char *what, u32 addr)
{
    snprintf(pp_fault_msg, sizeof pp_fault_msg, "%s (0x%08X)", what, addr);
    if (pp_fault_jmp) longjmp(*pp_fault_jmp, 1);
    fprintf(stderr, "pp_fault: %s\n", pp_fault_msg);
    abort();
}

#define MAXREG 256
static struct { u32 addr; const char *name; pp_thunk fn; } g_reg[MAXREG];
static int g_nreg;
void pp_register(u32 addr, const char *name, pp_thunk fn)
{
    if (g_nreg < MAXREG) { g_reg[g_nreg].addr = addr; g_reg[g_nreg].name = name; g_reg[g_nreg].fn = fn; g_nreg++; }
}

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))

/* IPA register-parameter maps of -O3 internal ROM functions, used when a
 * port calls one of them as ROM code (validation build only). */
#define MAXIPA 128
static struct { u32 addr; char map[200]; } g_ipa[MAXIPA];
static int g_nipa;
void pp_set_ipa_map(u32 addr, const char *map)
{
    if (g_nipa < MAXIPA) { g_ipa[g_nipa].addr = addr; snprintf(g_ipa[g_nipa].map, 200, "%s", map); g_nipa++; }
}
static const char *GPRN[32] = { "zero","at","v0","v1","a0","a1","a2","a3","t0","t1","t2","t3","t4","t5","t6","t7",
                                "s0","s1","s2","s3","s4","s5","s6","s7","t8","t9","k0","k1","gp","sp","fp","ra" };
static int place_ipa(MipsCpu *c, u32 addr, int n, const PPArg *args)
{
    for (int k = 0; k < g_nipa; k++) {
        if (g_ipa[k].addr != addr) continue;
        char buf[200]; snprintf(buf, sizeof buf, "%s", g_ipa[k].map);
        int i = 0;
        for (char *tok = strtok(buf, ","); tok && i < n; tok = strtok(NULL, ","), i++) {
            u32 w;
            if (args[i].k == 'f') memcpy(&w, &args[i].v.f, 4); else w = args[i].v.i;
            if (!strncmp(tok, "k:", 2) || !strncmp(tok, "kf:", 3)) continue;
            if (!strncmp(tok, "sp+", 3)) { pp_st_u32((u32)c->r[29] + (u32)strtoul(tok + 3, 0, 0), w); continue; }
            if (tok[0] == 'f' && tok[1] >= '0' && tok[1] <= '9') { c->f[atoi(tok + 1)] = w; continue; }
            for (int r = 0; r < 32; r++) if (!strcmp(tok, GPRN[r])) c->r[r] = SX(w);
        }
        return 1;
    }
    return 0;
}
static void wr32(u32 a, u32 v) { pp_st_u32(a, v); }

PPRet pp_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r;
    memset(&r, 0, sizeof r);
    (void)sig;
    if (pp_prefer_ports)
        for (int i = 0; i < g_nreg; i++)
            if (g_reg[i].addr == addr) { pp_port_calls++; return g_reg[i].fn(args); }
    /* o32: run the ROM callee in mipsi, stack just below the shadow stack */
    MipsCpu c;
    mipsi_init(&c);
    u32 sp = ((pp_sp - 0x100) & ~7u);
    c.r[29] = SX(sp);
    int slot = 0, fp_ok = 1, nf = 0;
    if (place_ipa(&c, addr, n, args)) n = 0;   /* args already placed */
    for (int i = 0; i < n; i++) {
        char k = args[i].k;
        if (k == 'd' || k == 'l') slot = (slot + 1) & ~1;
        if ((k == 'f' || k == 'd') && fp_ok && nf < 2) {
            int fr = 12 + 2 * nf;
            if (k == 'f') memcpy(&c.f[fr], &args[i].v.f, 4);
            else { u64 u; memcpy(&u, &args[i].v.d, 8); c.f[fr] = (u32)u; c.f[fr + 1] = (u32)(u >> 32); }
            nf++;
            slot += k == 'd' ? 2 : 1;
            continue;
        }
        fp_ok = 0;
        u32 w[2]; int nw = 1;
        if (k == 'i') w[0] = args[i].v.i;
        else if (k == 'f') memcpy(&w[0], &args[i].v.f, 4);
        else { u64 u; if (k == 'd') memcpy(&u, &args[i].v.d, 8); else u = args[i].v.l;
               w[0] = (u32)(u >> 32); w[1] = (u32)u; nw = 2; }
        for (int j = 0; j < nw; j++, slot++) {
            if (slot < 4) c.r[4 + slot] = SX(w[j]);
            else wr32(sp + 4 * slot, w[j]);
        }
    }
    (void)label;
    pp_rom_calls++;
    if (mipsi_call(&c, addr, 50000000) != 0) {
        pp_callee_faults++;
        snprintf(pp_fault_msg, sizeof pp_fault_msg, "ROM callee %s 0x%08X: %s", label, addr, c.fault_msg);
        if (pp_fault_jmp) longjmp(*pp_fault_jmp, 1);
    }
    r.i = (u32)c.r[2];
    r.i2 = (u32)c.r[3];
    memcpy(&r.f, &c.f[0], 4);
    { u64 u = (u64)c.f[1] << 32 | c.f[0]; memcpy(&r.d, &u, 8); }
    return r;
}

#define COLLECT() PPArg a[16]; va_list ap; va_start(ap, n); \
    for (int i = 0; i < n && i < 16; i++) a[i] = va_arg(ap, PPArg); va_end(ap)
void pp_call_v(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); pp_call(addr, sig, label, n, a); }
u32  pp_call_i(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return pp_call(addr, sig, label, n, a).i; }
f32  pp_call_f(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return pp_call(addr, sig, label, n, a).f; }
f64  pp_call_d(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return pp_call(addr, sig, label, n, a).d; }
u64  pp_call_l(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); PPRet r = pp_call(addr, sig, label, n, a);
    return (u64)r.i << 32 | r.i2; }
