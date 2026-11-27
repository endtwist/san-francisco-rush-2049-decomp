/* tools/playable/discover.c — DEVELOPMENT-ONLY reach discovery for the
 * playable runner. Never part of gamecore or the app.
 *
 * Linked into a second runner binary (run_discover) INSTEAD of the production
 * stub sink (rt/pp_fallback_stub.c, behind the shim table): a pp_call to an address with no C port is
 * still recorded exactly like a stub (same counters, same reach order, so the
 * runner's STUB lines are unchanged), but it then runs the resident ROM code in
 * the mipsi interpreter on the live mirror, so the boot run continues past it
 * and shows which further unported functions the game reaches (the worklist
 * beyond the first stub). Inside the ROM run every `jal` to an address with a
 * C port dispatches back to that port (lazy entry hooks); a `jal` to an
 * unported address is recorded as reached (label "rom:<caller>").
 *
 * This answers "what does the game reach next, in what order" only; nothing
 * about it is validation and no result of a discovery run counts as a port.
 * Use: tools/playable/run --discover [--modes | runner args]. */
#include "pp_rt.h"
#include "mipsi.h"
#include "boot.h"
#include "shims/pp_shims.h"
#include <stdio.h>
#include <stdlib.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

#define PP_MAX_SEEN 4096
static u32 g_seen[PP_MAX_SEEN];
static long g_count[PP_MAX_SEEN], g_mark[PP_MAX_SEEN];
static const char *g_label[PP_MAX_SEEN];
static int g_nseen;

int pp_stub_stats(u32 *addr, long *count, const char **label, int max)
{
    for (int i = 0; i < g_nseen && i < max; i++) {
        if (addr) addr[i] = g_seen[i];
        if (count) count[i] = g_count[i];
        if (label) label[i] = g_label[i];
    }
    return g_nseen;
}
int pp_stub_frame_stats(u32 *addr, long *count, const char **label, int max)
{
    int n = 0;
    for (int i = 0; i < g_nseen; i++) {
        long d = g_count[i] - g_mark[i];
        if (d <= 0) continue;
        if (n < max) { if (addr) addr[n] = g_seen[i]; if (count) count[n] = d; if (label) label[n] = g_label[i]; }
        n++;
    }
    return n;
}
void pp_stub_frame_mark(void) { for (int i = 0; i < g_nseen; i++) g_mark[i] = g_count[i]; }
void pp_stub_stats_reset(void) { pp_stub_frame_mark(); }
void pp_set_ipa_map(u32 addr, const char *map) { (void)addr; (void)map; }

static void note(u32 addr, const char *label)
{
    for (int i = 0; i < g_nseen; i++) if (g_seen[i] == addr) { g_count[i]++; return; }
    if (g_nseen < PP_MAX_SEEN) { g_seen[g_nseen] = addr; g_count[g_nseen] = 1; g_label[g_nseen] = label; g_nseen++; }
}

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))
static int g_depth;

/* o32 argument words of a call per the port's signature */
static int args_from_cpu(MipsCpu *c, const char *sig, PPArg *a)
{
    int n = 0, slot = 0, fp_ok = 1, nf = 0;
    u32 sp = (u32)c->r[29];
    for (const char *s = sig; s && *s && n < PP_MAXARGS; s++, n++) {
        char k = *s;
        if (k == 'd' || k == 'l') slot = (slot + 1) & ~1;
        if ((k == 'f' || k == 'd') && fp_ok && nf < 2) {
            int fr = 12 + 2 * nf;
            if (k == 'f') { a[n].k = 'f'; memcpy(&a[n].v.f, &c->f[fr], 4); }
            else { u64 u = (u64)c->f[fr + 1] << 32 | c->f[fr]; a[n].k = 'd'; memcpy(&a[n].v.d, &u, 8); }
            nf++; slot += k == 'd' ? 2 : 1; continue;
        }
        fp_ok = 0;
        u32 w[2]; int nw = (k == 'd' || k == 'l') ? 2 : 1;
        for (int j = 0; j < nw; j++, slot++) w[j] = slot < 4 ? (u32)c->r[4 + slot] : pp_ld_u32(sp + 4 * (u32)slot);
        if (k == 'i') { a[n].k = 'i'; a[n].v.i = w[0]; }
        else if (k == 'f') { a[n].k = 'f'; memcpy(&a[n].v.f, &w[0], 4); }
        else { u64 u = (u64)w[0] << 32 | w[1]; a[n].k = k; if (k == 'd') memcpy(&a[n].v.d, &u, 8); else a[n].v.l = u; }
    }
    return n;
}

static int port_hook(MipsCpu *c, uint32_t addr, void *user)
{
    (void)user;
    const PPPortInfo *p = pp_lookup(addr);
    if (!p) return 0;
    PPArg a[PP_MAXARGS];
    int n = args_from_cpu(c, p->sig, a);
    u32 save = pp_sp;
    pp_sp = ((u32)c->r[29] - 0x10) & ~7u;
    PPRet r = pp_call(addr, p->sig, p->name, n, a);
    pp_sp = save;
    c->r[2] = SX(r.i); c->r[3] = SX(r.i2);
    if (p->ret == 'f') memcpy(&c->f[0], &r.f, 4);
    else if (p->ret == 'd') { u64 u; memcpy(&u, &r.d, 8); c->f[0] = (u32)u; c->f[1] = (u32)(u >> 32); }
    return 1;
}

static int shim_hook(MipsCpu *c, uint32_t addr, void *user)
{
    (void)user;
    const PPShim *sh = pp_shim_lookup(addr);
    if (!sh || !sh->info) return 0;
    PPArg a[PP_MAXARGS];
    int n = args_from_cpu(c, sh->info->sig, a);
    u32 save = pp_sp;
    pp_sp = ((u32)c->r[29] - 0x10) & ~7u;
    PPRet r = pp_shim_invoke(sh, n, sh->info->sig, a);
    pp_sp = save;
    c->r[2] = SX(r.i); c->r[3] = SX(r.i2);
    if (sh->info->ret == 'f') memcpy(&c->f[0], &r.f, 4);
    return 1;
}

static char g_lab[PP_MAX_SEEN][24];
static int g_nlab;
static void observer(MipsCpu *c, uint32_t target, uint32_t site, void *user)
{
    (void)c; (void)user;
    if (pp_lookup(target)) { mipsi_set_hook(target, port_hook, NULL); return; }
    { const PPShim *sh = pp_shim_lookup(target); if (sh) { if (sh->info) mipsi_set_hook(target, shim_hook, NULL); return; } }
    for (int i = 0; i < g_nseen; i++) if (g_seen[i] == target) { g_count[i]++; return; }
    const char *l = "rom";
    if (g_nlab < PP_MAX_SEEN) { snprintf(g_lab[g_nlab], 24, "rom@%08X", site); l = g_lab[g_nlab++]; }
    note(target, l);
}

PPRet pp_stub_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r; memset(&r, 0, sizeof r);
    note(addr, label);
    if (!mipsi_mem) { mipsi_mem = gc_rdram; }
    MipsCpu c; mipsi_init(&c);
    u32 sp = (pp_sp - 0x80) & ~7u;
    c.r[29] = SX(sp);
    int slot = 0, fp_ok = 1, nf = 0;
    for (int i = 0; i < n; i++) {
        char k = args[i].k;
        if (k == 'd' || k == 'l') slot = (slot + 1) & ~1;
        if ((k == 'f' || k == 'd') && fp_ok && nf < 2) {
            int fr = 12 + 2 * nf;
            if (k == 'f') memcpy(&c.f[fr], &args[i].v.f, 4);
            else { u64 u; memcpy(&u, &args[i].v.d, 8); c.f[fr] = (u32)u; c.f[fr + 1] = (u32)(u >> 32); }
            nf++; slot += k == 'd' ? 2 : 1; continue;
        }
        fp_ok = 0;
        u32 w[2]; int nw = 1;
        if (k == 'i') w[0] = args[i].v.i;
        else if (k == 'f') memcpy(&w[0], &args[i].v.f, 4);
        else { u64 u; if (k == 'd') memcpy(&u, &args[i].v.d, 8); else u = args[i].v.l; w[0] = (u32)(u >> 32); w[1] = (u32)u; nw = 2; }
        for (int j = 0; j < nw; j++, slot++) { if (slot < 4) c.r[4 + slot] = SX(w[j]); else pp_st_u32(sp + 4 * (u32)slot, w[j]); }
    }
    (void)sig;
    mipsi_set_call_observer(observer, NULL);
    g_depth++;
    if (mipsi_call(&c, addr, 20000000) != 0)
        fprintf(stderr, "DISCOVER: ROM run of 0x%08X (%s) faulted: %s\n", addr, label ? label : "?", c.fault_msg);
    g_depth--;
    r.i = (u32)c.r[2]; r.i2 = (u32)c.r[3];
    memcpy(&r.f, &c.f[0], 4);
    { u64 u = (u64)c.f[1] << 32 | c.f[0]; memcpy(&r.d, &u, 8); }
    return r;
}

/* mirror + scratch contiguous (mipsi addresses the scratch at phys 8 MB) */
__attribute__((constructor)) static void discover_mem(void)
{
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
}
