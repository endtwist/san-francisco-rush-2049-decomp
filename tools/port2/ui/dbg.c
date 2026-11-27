/* tools/port2/ui/dbg.c — divergence debugger for wave-2 ui hand decompilation.
 *
 *   dbg NAME~TAG DUMP PARENTHEX HIT [args=MAP] [-ipa FILE]
 *   dbg NAME~TAG DUMP direct
 *
 * Reproduces one oracle differential (same method as game/runtime/test/oracle.c:
 * capture the HIT-th real entry of NAME under PARENT in mipsi; REF = ROM code,
 * CAND = the variant's C with every callee as ROM code) and prints
 *   - the top-level call sequence of REF (jal sites inside NAME) and of CAND
 *     (pp_call -> ROM fallback), with a0-a3 / args, so the first diverging call
 *     shows where the C goes wrong;
 *   - every RDRAM byte where REF and CAND differ (orig / ref / cand).
 * Links the variant objects of tools/port2/ui/vtest.py; contains its own copy of
 * the ROM fallback (wave-1 rt/pp_fallback_rom.c logic) with tracing. */
#include "mipsi.h"
#include "pp_rt.h"
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("pp_mem.h")
#include "pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))
jmp_buf *pp_fault_jmp_dummy;
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];
static const PPPortInfo *g_info;
static uint32_t g_lo, g_hi;
static int g_trace = 1, g_depth;

/* ---- ROM fallback with trace (copy of wave-1 logic) --------------------- */
#define MAXIPA 256
static struct { u32 addr; char map[200]; } g_ipa[MAXIPA];
static int g_nipa;
void pp_set_ipa_map(u32 addr, const char *map)
{ if (g_nipa < MAXIPA) { g_ipa[g_nipa].addr = addr; snprintf(g_ipa[g_nipa].map, 200, "%s", map); g_nipa++; } }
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
PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r; memset(&r, 0, sizeof r); (void)sig;
    if (g_trace && g_depth == 0) {
        printf("  CAND call %-24s 0x%08X (", label, addr);
        for (int i = 0; i < n; i++) {
            if (args[i].k == 'f') printf("%s%g", i ? ", " : "", args[i].v.f);
            else printf("%s0x%X", i ? ", " : "", args[i].v.i);
        }
        printf(")\n");
    }
    MipsCpu c; mipsi_init(&c);
    u32 sp = ((pp_sp - 0x100) & ~7u);
    c.r[29] = SX(sp);
    int slot = 0, fp_ok = 1, nf = 0;
    if (place_ipa(&c, addr, n, args)) n = 0;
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
        else { u64 u; if (k == 'd') memcpy(&u, &args[i].v.d, 8); else u = args[i].v.l;
               w[0] = (u32)(u >> 32); w[1] = (u32)u; nw = 2; }
        for (int j = 0; j < nw; j++, slot++) {
            if (slot < 4) c.r[4 + slot] = SX(w[j]); else pp_st_u32(sp + 4 * slot, w[j]);
        }
    }
    g_depth++;
    int rr = mipsi_call(&c, addr, 50000000);
    g_depth--;
    if (rr != 0) {
        snprintf(pp_fault_msg, sizeof pp_fault_msg, "ROM callee %s 0x%08X: %s", label, addr, c.fault_msg);
        if (pp_fault_jmp) longjmp(*pp_fault_jmp, 1);
    }
    r.i = (u32)c.r[2]; r.i2 = (u32)c.r[3];
    memcpy(&r.f, &c.f[0], 4);
    { u64 u = (u64)c.f[1] << 32 | c.f[0]; memcpy(&r.d, &u, 8); }
    if (g_trace && g_depth == 0) printf("       -> v0=0x%X\n", r.i);
    return r;
}

static void ref_obs(MipsCpu *c, uint32_t t, uint32_t site, void *u)
{
    (void)u;
    if (site >= g_lo && site < g_hi)
        printf("  REF  call %08X from %08X (a0=0x%X a1=0x%X a2=0x%X a3=0x%X f12=%g)\n", t, site,
               (u32)c->r[4], (u32)c->r[5], (u32)c->r[6], (u32)c->r[7], *(float *)&c->f[12]);
}

static uint8_t *g_snap, *g_ref;
static int g_hit, g_want;
static char g_argmap[256];

static void args_from_map(const MipsCpu *c, const char *sig, PPArg *a)
{
    char buf[256]; snprintf(buf, sizeof buf, "%s", g_argmap);
    int i = 0;
    for (char *tok = strtok(buf, ","); tok && sig[i]; tok = strtok(NULL, ","), i++) {
        uint32_t w = 0; int isf = 0; float fv = 0;
        if (!strncmp(tok, "sp+", 3)) w = pp_ld_u32((uint32_t)c->r[29] + (uint32_t)strtoul(tok + 3, 0, 0));
        else if (!strncmp(tok, "kf:", 3)) { fv = strtof(tok + 3, 0); isf = 1; }
        else if (!strncmp(tok, "k:", 2)) w = (uint32_t)strtoll(tok + 2, 0, 0);
        else if (tok[0] == 'f' && tok[1] >= '0' && tok[1] <= '9') { w = c->f[atoi(tok + 1)]; }
        else for (int r = 0; r < 32; r++) if (!strcmp(tok, GPRN[r])) w = (uint32_t)c->r[r];
        a[i].k = sig[i];
        if (sig[i] == 'f') { if (isf) a[i].v.f = fv; else memcpy(&a[i].v.f, &w, 4); }
        else a[i].v.i = isf ? (uint32_t)fv : w;
    }
}
static void args_o32(const MipsCpu *c, const char *sig, PPArg *a)
{
    int slot = 0, nf = 0, fp_ok = 1;
    for (int i = 0; sig[i]; i++) {
        a[i].k = sig[i];
        if ((sig[i] == 'f') && fp_ok && nf < 2) { memcpy(&a[i].v.f, &c->f[12 + 2 * nf], 4); nf++; slot++; continue; }
        fp_ok = 0;
        uint32_t w = slot < 4 ? (uint32_t)c->r[4 + slot] : pp_ld_u32((uint32_t)c->r[29] + 4 * slot);
        slot++;
        if (sig[i] == 'f') memcpy(&a[i].v.f, &w, 4); else a[i].v.i = w;
    }
}

static void differential(const MipsCpu *entry, const PPArg *args, uint32_t below_sp)
{
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    uint32_t sp = (below_sp - 0x800) & ~7u;
    MipsCpu r;
    if (entry) r = *entry; else mipsi_init(&r);
    r.r[29] = SX(sp); r.icount = 0;
    if (entry) for (int i = 4; i < 12; i++) pp_st_u32(sp + 4 * i, pp_ld_u32((uint32_t)entry->r[29] + 4 * i));
    printf("== REF (ROM) ==\n");
    mipsi_clear_hooks();
    mipsi_set_call_observer(ref_obs, NULL);
    int rr = mipsi_call(&r, g_info->addr, 200000000);
    mipsi_set_call_observer(NULL, NULL);
    printf("  REF %s, %llu instr, v0=0x%X f0=%g\n", rr ? r.fault_msg : "ok", (unsigned long long)r.icount, (u32)r.r[2], *(float *)&r.f[0]);
    memcpy(g_ref, mipsi_mem, GC_RDRAM_SIZE);
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = sp;
    printf("== CAND (C) ==\n");
    jmp_buf jb; PPRet cr; memset(&cr, 0, sizeof cr);
    pp_fault_jmp = &jb;
    if (setjmp(jb) == 0) cr = g_info->fn(args);
    else printf("  CAND FAULT: %s\n", pp_fault_msg);
    pp_fault_jmp = NULL;
    printf("  CAND ret i=0x%X f=%g\n", cr.i, cr.f);
    int nd = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++)
        if (mipsi_mem[i] != g_ref[i]) {
            if (nd < 64) printf("  DIFF 0x%08X orig %02X ref %02X cand %02X\n", 0x80000000u | i, g_snap[i], g_ref[i], mipsi_mem[i]);
            nd++;
        }
    long ch = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++) ch += g_ref[i] != g_snap[i];
    printf("== %d bytes differ (REF changed %ld)\n", nd, ch);
}

static int hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)addr; (void)u;
    if (++g_hit != g_want) return 0;
    PPArg a[16];
    if (g_argmap[0]) args_from_map(c, g_info->sig, a); else args_o32(c, g_info->sig, a);
    printf("entry: a0=0x%X a1=0x%X a2=0x%X a3=0x%X s0=0x%X s1=0x%X s2=0x%X fp=0x%X sp=0x%X\n", (u32)c->r[4], (u32)c->r[5],
           (u32)c->r[6], (u32)c->r[7], (u32)c->r[16], (u32)c->r[17], (u32)c->r[18], (u32)c->r[30], (u32)c->r[29]);
    differential(c, a, (uint32_t)c->r[29]);
    return 2;
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: dbg NAME~TAG DUMP PARENTHEX|direct [HIT] [args=MAP] [-ipa FILE] [-size N]\n"); return 2; }
    g_snap = malloc(PP_MEM_SIZE); g_ref = malloc(PP_MEM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem; pp_scratch = mipsi_mem + GC_RDRAM_SIZE; pp_sp = PP_STACK_TOP;
    pp_prefer_ports = 0;
    g_info = pp_lookup_name(argv[1]);
    if (!g_info) { fprintf(stderr, "no %s in registry\n", argv[1]); return 2; }
    uint32_t size = 0x1000;
    g_want = 1;
    for (int i = 4; i < argc; i++) {
        if (!strncmp(argv[i], "args=", 5)) snprintf(g_argmap, sizeof g_argmap, "%s", argv[i] + 5);
        else if (!strcmp(argv[i], "-ipa") && i + 1 < argc) {
            FILE *im = fopen(argv[++i], "r"); unsigned a; char m[200];
            while (im && fscanf(im, "%x %199s", &a, m) == 2) pp_set_ipa_map(a, m);
            if (im) fclose(im);
        } else if (!strcmp(argv[i], "-size") && i + 1 < argc) size = (uint32_t)strtoul(argv[++i], 0, 0);
        else if (strcmp(argv[3], "entry") || i != 4) g_want = atoi(argv[i]);
    }
    g_lo = g_info->addr; g_hi = g_info->addr + size;
    gzFile f = gzopen(argv[2], "rb");
    if (!f || gzread(f, mipsi_mem, GC_RDRAM_SIZE) != (int)GC_RDRAM_SIZE) { fprintf(stderr, "dump\n"); return 1; }
    gzclose(f);
    if (!(mipsi_mem[0x400] == 0x3C && mipsi_mem[0x401] == 0x08)) gc_deswap_words(mipsi_mem, GC_RDRAM_SIZE);
    if (!strcmp(argv[3], "entry")) {      /* dbg NAME~TAG DUMP entry REGS [args=MAP] */
        FILE *rf = fopen(argv[4], "r");
        if (!rf) { fprintf(stderr, "regs\n"); return 1; }
        MipsCpu c; mipsi_init(&c);
        char k[16]; unsigned long long v;
        while (fscanf(rf, "%15s %llx", k, &v) == 2) {
            if (k[0] == 'r') c.r[atoi(k + 1)] = v;
            else if (k[0] == 'f') c.f[atoi(k + 1)] = (uint32_t)v;
            else if (!strcmp(k, "hi")) c.hi = v; else if (!strcmp(k, "lo")) c.lo = v;
        }
        fclose(rf);
        PPArg a[16];
        if (g_argmap[0]) args_from_map(&c, g_info->sig, a); else args_o32(&c, g_info->sig, a);
        printf("entry: a0=0x%X a1=0x%X a2=0x%X a3=0x%X s0=0x%X s1=0x%X s2=0x%X fp=0x%X sp=0x%X\n", (u32)c.r[4], (u32)c.r[5],
               (u32)c.r[6], (u32)c.r[7], (u32)c.r[16], (u32)c.r[17], (u32)c.r[18], (u32)c.r[30], (u32)c.r[29]);
        g_hit = 0; differential(&c, a, PP_STACK_TOP);
        return 0;
    }
    if (!strcmp(argv[3], "direct")) { PPArg a[16]; memset(a, 0, sizeof a); differential(NULL, a, PP_STACK_TOP); return 0; }
    unsigned parent = (unsigned)strtoul(argv[3], 0, 16);
    mipsi_set_hook(g_info->addr, hook, NULL);
    MipsCpu c; mipsi_init(&c);
    mipsi_call(&c, parent, 300000000);
    if (g_hit < g_want) printf("only %d hits\n", g_hit);
    return 0;
}
