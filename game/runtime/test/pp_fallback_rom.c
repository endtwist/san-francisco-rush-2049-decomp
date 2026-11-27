/*
 * pp_fallback_rom — validation-build fallback for a call to an address with no C port.
 *
 * pp_unported_call runs the original ROM code in the mipsi interpreter on the same memory
 * (gc_rdram is mipsi_mem), with an o32 argument setup. That lets the oracle diff one ported
 * function against the ROM while its callees are still ROM code. Never linked into the
 * production build; pp_fallback_stub.c is linked there instead.
 *
 * ROM: none (C helper)
 */
#include "pp_registry.h"
#include "pp_mem.h"
#include "mipsi.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];
int pp_callee_faults;

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))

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

/* ROM frame size of the function at addr: its first `addiu sp,sp,-N` (0 if
 * none before a `jr ra` in the first 16 instructions). */
static u32 rom_frame_of(u32 addr)
{
    for (int i = 0; i < 16; i++) {
        u32 a = (addr + 4u * (u32)i) & 0x1FFFFFFFu;
        if (!gc_rdram || a + 4 > GC_RDRAM_SIZE) return 0;
        u32 w = (u32)gc_rdram[a] << 24 | (u32)gc_rdram[a + 1] << 16 | (u32)gc_rdram[a + 2] << 8 | gc_rdram[a + 3];
        if ((w >> 16) == 0x27BDu && (w & 0x8000u)) return 0x10000u - (w & 0xFFFFu);
        if (w == 0x03E00008u) return 0;
    }
    return 0;
}

/* Stack pointer of a ROM callee -- the ROM's own, not a gap.
 *   1. the innermost live shadow frame is ROM-exact (PP_FRAME_ROM, pp_sp ==
 *      pp_frame_rom_sp): its bottom is the ROM caller's sp with the o32
 *      outgoing-argument area free -> pp_sp exactly, as on the N64;
 *   2. a port is running (pp_call / pp_run_port record it and pp_sp at its
 *      entry E): exact = E - F, F = the caller's ROM frame (its first `addiu
 *      sp,sp,-N`), used whenever every C frame ends above the callee's
 *      home/outgoing area (exact + out <= pp_sp: packed generated frames are
 *      smaller than the ROM's). A packed C frame of the ROM's size is NOT
 *      taken as the ROM layout (race/branch.c's 0x20 frame inside the 0x800D3430
 *      adapter matches that wrapper's ROM frame by coincidence and keeps its
 *      locals where the ROM has the callee's outgoing area);
 *   3. otherwise (C frame as big as / bigger than the ROM's: a romslots port
 *      with extra locals, a nested C helper; or no running port recorded) just
 *      below every C frame, at pp_sp - out: never over a live C local.
 * The old fixed 0x100 gap is gone.
 * out = the o32 outgoing area of this call: 16 + the stack-passed words. */
u32 pp_fallback_sp(int out)
{
    if (pp_frame_rom_sp && pp_frame_rom_sp == pp_sp) return pp_sp_n64() & ~7u;
    const PPPortInfo *cur = pp_cur_port;
    if (cur) {
        u32 rf = rom_frame_of(cur->addr);
        u32 exact = (pp_cur_entry_sp - rf) & ~7u;
        if (rf && exact + (u32)out <= pp_sp_n64()) return exact;
    }
    return (pp_sp_n64() - (u32)out) & ~7u;
}

static int out_words(int n, const PPArg *args, u32 addr)
{
    int slot = 0, fp_ok = 1, nf = 0, maxw = 4;
    for (int k = 0; k < g_nipa; k++)
        if (g_ipa[k].addr == addr) {
            const char *q = g_ipa[k].map;
            while ((q = strstr(q, "sp+")) != NULL) { int o = (int)strtoul(q + 3, 0, 0); if (o / 4 + 1 > maxw) maxw = o / 4 + 1; q += 3; }
            return maxw;
        }
    for (int i = 0; i < n; i++) {
        char k = args[i].k;
        if (k == 'd' || k == 'l') slot = (slot + 1) & ~1;
        if ((k == 'f' || k == 'd') && fp_ok && nf < 2) { nf++; slot += k == 'd' ? 2 : 1; continue; }
        fp_ok = 0;
        slot += k == 'd' || k == 'l' ? 2 : 1;
    }
    return slot > maxw ? slot : maxw;
}

PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r;
    memset(&r, 0, sizeof r);
    (void)sig;
    /* o32: run the ROM callee in mipsi at the ROM's stack pointer (pp_fallback_sp) */
    MipsCpu c;
    mipsi_init(&c);
    u32 sp = pp_fallback_sp(4 * out_words(n, args, addr));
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
            else pp_st_u32(sp + 4 * slot, w[j]);
        }
    }
    static int trace = -1;
    if (trace < 0) trace = getenv("PP_TRACE_CALLS") != NULL;
    if (trace) fprintf(stderr, "PP_TRACE_CALLS ROM %s 0x%08X n=%d a0=%08X a1=%08X\n", label, addr, n, (u32)c.r[4], (u32)c.r[5]);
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
