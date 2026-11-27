/* coverage/1/tools/loopdiff.c — bounded ROM-vs-port differential for functions
 * that never return (thread bodies: `for (;;) { osRecvMesg(...); ... }`), which the
 * stock oracle cannot execute (REF exhausts its budget -> INVALID).
 *
 * Same isolation as rt/oracle.c: REF = the ROM code of NAME in mipsi; CAND = the
 * ported C with pp_prefer_ports=0 (every callee outside its file runs as ROM code).
 * Bounding: a mipsi entry hook on STOP (a ROM callee, e.g. osRecvMesg) answers its
 * first K-1 calls with v0=0 + immediate return (identically for both sides, since
 * the C side's ROM callees run in the same mipsi with the same hooks) and STOPS the
 * run on the K-th call. Extra stub=ADDR[:V0] hooks return V0 at once (default 0).
 * PASS iff after both runs stop at the K-th STOP entry: 8 MB RDRAM byte-identical,
 * both stopped by the hook (not by a real fault), and the hooked calls (STOP and
 * stubs) form the identical sequence of (address, a0..a3) on both sides.
 * poke=ADDR:BYTES:HEX writes a big-endian value into the dump first (perturbed real
 * state, applied before the snapshot so REF and CAND start identical).
 *
 * usage: loopdiff NAME DUMP STOPHEX[/N] K [stub=HEX[/N][:V0]]... [poke=HEX:N:HEX]... [ARG...]
 *   /N = number of declared args of that hooked callee (default 4; >4 = stack words)
 * exit 0 = PASS. Prints one line. */
#include "mipsi.h"
#include "pp_rt.h"
#include "pp_mem.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../../../../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];
#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))

static uint32_t g_stop; static int g_k, g_hits;
/* call log of every hooked entry (stop + stubs): addr, a0..a3 */
/* (addr, arg0..arg6): only the callee's N declared args (a0..a3, then the o32
 * outgoing stack words at sp+16..); unused slots stay 0 so dead registers are ignored */
static uint32_t g_log[2][128][8]; static int g_nlog[2], g_side;
static uint32_t g_hka[20]; static int g_hkn[20], g_nhk;
static void logcall(MipsCpu *c, uint32_t a)
{
    int n = g_nlog[g_side], na = 4;
    for (int i = 0; i < g_nhk; i++) if (g_hka[i] == a) na = g_hkn[i];
    if (n < 128) {
        memset(g_log[g_side][n], 0, sizeof g_log[0][0]);
        g_log[g_side][n][0] = a;
        for (int i = 0; i < na && i < 7; i++)
            g_log[g_side][n][1 + i] = i < 4 ? (uint32_t)c->r[4 + i] : pp_ld_u32((uint32_t)c->r[29] + 4 * i);
    }
    g_nlog[g_side]++;
}
static uint32_t parse_hk(const char *s, char **e)   /* HEX[/N] -> addr, records N */
{
    uint32_t a = (uint32_t)strtoul(s, e, 16); int n = 4;
    if (**e == '/') n = (int)strtol(*e + 1, e, 0);
    if (g_nhk < 20) { g_hka[g_nhk] = a; g_hkn[g_nhk] = n; g_nhk++; }
    return a;
}
static int stop_hook(MipsCpu *c, uint32_t a, void *u)
{
    (void)u; logcall(c, a);
    if (++g_hits >= g_k) return 2;
    c->r[2] = 0; return 1;
}
static uint32_t g_stubv[16]; static uint32_t g_stuba[16]; static int g_nstub;
static int stub_hook(MipsCpu *c, uint32_t a, void *u)
{
    (void)u; logcall(c, a);
    for (int i = 0; i < g_nstub; i++) if (g_stuba[i] == a) { c->r[2] = SX(g_stubv[i]); return 1; }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 5) { fprintf(stderr, "usage: loopdiff NAME DUMP STOPHEX K [stub=..] [poke=..] [ARG..]\n"); return 2; }
    const char *name = argv[1], *dump = argv[2];
    { char *e; g_stop = parse_hk(argv[3], &e); } g_k = atoi(argv[4]);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem; pp_scratch = mipsi_mem + GC_RDRAM_SIZE; pp_sp = PP_STACK_TOP;
    pp_rt_init();
    gzFile f = gzopen(dump, "rb");
    if (!f || gzread(f, mipsi_mem, GC_RDRAM_SIZE) != (int)GC_RDRAM_SIZE) { printf("SKIP %s: dump %s\n", name, dump); return 3; }
    gzclose(f);
    if (!(mipsi_mem[0x400] == 0x3C && mipsi_mem[0x401] == 0x08)) gc_deswap_words(mipsi_mem, GC_RDRAM_SIZE);
    const PPPortInfo *info = NULL;
    for (int i = 0; i < pp_registry_count; i++) if (!strcmp(pp_registry[i]->name, name)) info = pp_registry[i];
    if (!info) { printf("ERROR %s: not in registry\n", name); return 2; }
    PPArg args[8]; memset(args, 0, sizeof args); int na = 0;
    for (int i = 5; i < argc; i++) {
        if (!strncmp(argv[i], "stub=", 5)) {
            char *e; g_stuba[g_nstub] = parse_hk(argv[i] + 5, &e);
            g_stubv[g_nstub] = *e == ':' ? (uint32_t)strtoul(e + 1, 0, 0) : 0;
            mipsi_set_hook(g_stuba[g_nstub], stub_hook, NULL); g_nstub++;
        } else if (!strncmp(argv[i], "poke=", 5)) {
            char *e; uint32_t a = (uint32_t)strtoul(argv[i] + 5, &e, 16); int n = (int)strtol(e + 1, &e, 0);
            uint64_t v = strtoull(e + 1, 0, 16);
            for (int b = 0; b < n; b++) mipsi_mem[(a & 0x7FFFFF) + b] = (uint8_t)(v >> (8 * (n - 1 - b)));
        } else if (na < 8) { args[na].k = info->sig[na] ? info->sig[na] : 'i'; args[na].v.i = (uint32_t)strtoul(argv[i], 0, 0); na++; }
    }
    mipsi_set_hook(g_stop, stop_hook, NULL);
    uint8_t *snap = malloc(PP_MEM_SIZE), *ref = malloc(GC_RDRAM_SIZE);
    memcpy(snap, mipsi_mem, PP_MEM_SIZE);
    /* REF */
    MipsCpu r; mipsi_init(&r);
    uint32_t sp = (PP_STACK_TOP - 0x8000) & ~7u;
    r.r[29] = SX(sp);
    for (int i = 0; i < na && i < 4; i++) r.r[4 + i] = SX(args[i].v.i);
    g_side = 0; g_hits = 0;
    int rr = mipsi_call(&r, info->addr, 200000000);
    int rhits = g_hits, rstopped = rr != 0 && r.fault == 2;
    memcpy(ref, mipsi_mem, GC_RDRAM_SIZE);
    long changed = 0; for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++) changed += ref[i] != snap[i];
    if (!rstopped) { printf("INVALID %s: REF did not stop at K=%d (%s, %d hits)\n", name, g_k, rr ? r.fault_msg : "returned", rhits); return 4; }
    /* CAND */
    memcpy(mipsi_mem, snap, PP_MEM_SIZE);
    pp_sp = sp; pp_prefer_ports = 0;
    g_side = 1; g_hits = 0;
    jmp_buf jb; int cfault = 0; pp_fault_jmp = &jb;
    pp_port_reset();
    if (setjmp(jb) == 0) pp_run_port(info, args); else cfault = 1;
    pp_fault_jmp = NULL;
    int cstopped = cfault && strstr(pp_fault_msg, "stopped at") != NULL;
    long nd = 0; uint32_t first = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++) if (mipsi_mem[i] != ref[i]) { if (!nd) first = i; nd++; }
    int nl = g_nlog[0] < 128 ? g_nlog[0] : 128;
    int argsok = g_hits == rhits && g_nlog[0] == g_nlog[1] && !memcmp(g_log[0], g_log[1], sizeof g_log[0][0] * nl);
    int ok = cstopped && nd == 0 && argsok;
    if (!argsok || getenv("LOOPDIFF_V"))
        for (int i = 0; i < nl; i++)
            fprintf(stderr, "  call %2d REF %08X(%08X,%08X,%08X,%08X,%08X,%08X,%08X)\n          CAND %08X(%08X,%08X,%08X,%08X,%08X,%08X,%08X)\n", i,
                    g_log[0][i][0], g_log[0][i][1], g_log[0][i][2], g_log[0][i][3], g_log[0][i][4], g_log[0][i][5], g_log[0][i][6], g_log[0][i][7],
                    g_log[1][i][0], g_log[1][i][1], g_log[1][i][2], g_log[1][i][3], g_log[1][i][4], g_log[1][i][5], g_log[1][i][6], g_log[1][i][7]);
    printf("%s %s %s stop=%08X K=%d: REF %llu instr, %ld bytes changed; CAND %s; diff %ld bytes%s%06X; hooked calls %d/%d args %s\n",
           ok ? "PASS" : "FAIL", name, dump, g_stop, g_k, r.icount, changed,
           cstopped ? "stopped" : (cfault ? pp_fault_msg : "returned"), nd, nd ? " first @0x80" : "", nd ? first : 0,
           g_nlog[0], g_nlog[1], argsok ? "same" : "DIFFERENT");
    return ok ? 0 : 1;
}
