/* game/race/test/oracle_load.c — ROM-vs-C differential oracle of the race-load hand
 * ports of game/race/race_load.c and the race-frame ports of load_frame.c (load10 lane, references/race-rules.md).
 *
 * The method of race/test/oracle_hand.c, on one memory (gc_rdram == mipsi_mem):
 *   - REF  = the ROM function in mipsi on the (perturbed) real state;
 *   - CAND = the C hand port, every callee the ROM callee in mipsi (pp_prefer_ports 0),
 *            so a difference isolates the function under test;
 *   - compared: all 8 MB of RDRAM and the return value; VALIDATED needs ROM-written bytes
 *     in some differential;
 *   - ROM branch-outcome coverage of the function's own range over the REF runs.
 * States: emulator RDRAM dumps (big-endian, .gz read with zlib) of the real menus and the
 * race load (tools/gate/emu/capture_load10.py, dumps/load10/emu/): car select, the first
 * poll of state 0x40000, every 10th poll of the load (state 0x80000), the first race frame.
 * libultra's osRecvMesg / osSendMesg run as ROM code in mipsi (mfc0 / mtc0 are modelled;
 * a case that would block on an empty queue faults in mipsi -> INVALID, not counted).
 *
 * Case lines:  NAME DUMP [poke=ADDR:SIZE:HEX[,...]] [args=HEX[,...]] [stub=ADDR[:V0][,...]] [spin=N] [# ...]
 *   poke   bytes written into the state before the run (designed perturbations), SIZE 1/2/4;
 *   args   o32 integer arguments a0..a3 (same values for REF and CAND);
 *   stub   the ROM callee at ADDR returns at once with v0 = V0 on BOTH sides (callee not under
 *          test: the osRecvMesg == -1 branch, a resource request that would DMA from the
 *          cartridge, the saved-ghost binder); each stubbed call logs its address and a0..a3
 *          into RDRAM (STUBLOG), so the arguments are compared too;
 *   spin   the gfx-task count s16 0x8002EB70 is nonzero at entry and drops to 0 when the
 *          busy-wait has read it N times (REF: read observer on that halfword; CAND: the
 *          host spin hook race_load_spin_hook clears it): the two sides end in the same memory,
 *          the ROM's wait loop (both outcomes of its branches) is executed.
 * IPA callees (arguments in other registers than a0..): the target's own map below, plus
 * -i FILE ("ADDR MAP" lines: game/tests/oracle/test/ipa_maps.txt, e.g. 80095FD8 a1,a2).
 * Usage: oracle_load CASEFILE [-i IPAFILE] [-f NAME[,NAME...]] [-v] [-x] [-c covreport]   exit 1 on any FAIL. */
#include "runtime/pp_rt.h"
#include "runtime/test/mipsi.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

void race_load_slots_reset(void);
s32 race_load_venue(s32 idx, s32 async, s32 quiet);
void race_load_ghosts(void);
s32 race_load_cmp_name(u32 a, u32 b);
s32 race_load_cmp_name4(u32 a, u32 b);
PPRet pp_thunk_res_slot_release(const PPArg *a);      /* game/race/res_slot_release.c (native) */
extern void (*race_load_spin_hook)(void);
void race_frame_human_visibility(void);            /* game/race/load_frame.c */
PPRet pp_thunk_trk_edge_near(const PPArg *a);          /* game/race/trk_edge_near.c (native) */

static u32 run_slots_reset(const u32 *a) { (void)a; race_load_slots_reset(); return 0; }
static u32 run_venue(const u32 *a) { return (u32)race_load_venue((s32)a[0], (s32)a[1], (s32)a[2]); }
static u32 run_ghosts(const u32 *a) { (void)a; race_load_ghosts(); return 0; }
static u32 run_cmp(const u32 *a) { return (u32)race_load_cmp_name(a[0], a[1]); }
static u32 run_cmp4(const u32 *a) { return (u32)race_load_cmp_name4(a[0], a[1]); }
static u32 run_release(const u32 *a) { PPArg x = { 'i', { .i = a[0] } }; pp_thunk_res_slot_release(&x); return 0; }
static u32 run_visibility(const u32 *a) { (void)a; race_frame_human_visibility(); return 0; }
static u32 run_edge(const u32 *a)
{
    PPArg x[4] = { { 'i', { .i = a[0] } }, { 'i', { .i = a[1] } }, { 'i', { .i = a[2] } }, { 'f', { .i = a[3] } } };
    return pp_thunk_trk_edge_near(x).i;
}

typedef struct {
    const char *name; u32 addr; u32 size; u32 (*run)(const u32 *a);
    const char *ipa; int retcmp;
    int pass, fail, invalid, writes; long changed;
    u32 ret0; int nret, rvary;
    u8 *cov;
} Target;

/* sizes: tools/coverage/data/functions.csv (end - addr) */
static Target T[] = {
    { "slots_reset",  0x800A5BB8u, 0x174u, run_slots_reset, NULL, 0 },
    { "venue",        0x800BB9B0u, 0x838u, run_venue, NULL, 1 },
    { "ghosts",       0x800F6AB8u, 0x884u, run_ghosts, "800CBF2C=s1,s0,s3", 0 },
    { "cmp_name",     0x8009508Cu, 0x20u, run_cmp, NULL, 1 },
    { "cmp_name4",    0x8008AD48u, 0x24u, run_cmp4, NULL, 1 },
    { "slot_release", 0x80096130u, 0x108u, run_release, NULL, 0 },
    { "visibility",   0x800AEB54u, 0x1C4u, run_visibility, NULL, 0 },   /* load_frame.c */
    { "edge_near",    0x800AD4C8u, 0x108u, run_edge, NULL, 1 },          /* load_frame.c; REF: args[3] -> f18 */
};
#define NT (int)(sizeof T / sizeof T[0])

static u8 *g_snap, *g_ref;
static int g_verbose, g_failfast;

static int selected(const char *only, const char *n)
{
    if (!only) return 1;
    size_t l = strlen(n);
    for (const char *q = only; (q = strstr(q, n)); q += l)
        if ((q == only || q[-1] == ',') && (q[l] == 0 || q[l] == ',')) return 1;
    return 0;
}
static Target *find(const char *n) { for (int i = 0; i < NT; i++) if (!strcmp(T[i].name, n)) return &T[i]; return NULL; }
static void expand(const char *in, char *out, size_t n)
{
    const char *d = getenv("DUMPS"); if (!d) d = "dumps";
    const char *p = strstr(in, "${DUMPS}");
    if (p) snprintf(out, n, "%.*s%s%s", (int)(p - in), in, d, p + 8); else snprintf(out, n, "%s", in);
}

/* dump cache: the case files reuse a few dumps many times */
#define NCACHE 6
static struct { char path[1024]; u8 *d; unsigned age; } g_cache[NCACHE];
static unsigned g_clock;
static int load_dump(const char *path)
{
    for (int i = 0; i < NCACHE; i++)
        if (g_cache[i].d && !strcmp(g_cache[i].path, path)) { memcpy(mipsi_mem, g_cache[i].d, GC_RDRAM_SIZE); g_cache[i].age = ++g_clock; return 0; }
    gzFile f = gzopen(path, "rb");        /* gzread also reads an uncompressed file */
    if (!f) return -1;
    int n = gzread(f, mipsi_mem, GC_RDRAM_SIZE);
    gzclose(f);
    if (n != (int)GC_RDRAM_SIZE) return -1;
    int v = 0;
    for (int i = 1; i < NCACHE; i++) if (!g_cache[i].d || g_cache[i].age < g_cache[v].age) { v = i; if (!g_cache[i].d) break; }
    if (!g_cache[v].d) g_cache[v].d = malloc(GC_RDRAM_SIZE);
    memcpy(g_cache[v].d, mipsi_mem, GC_RDRAM_SIZE);
    snprintf(g_cache[v].path, sizeof g_cache[v].path, "%s", path); g_cache[v].age = ++g_clock;
    return 0;
}

static int apply_pokes(const char *spec)
{
    char buf[4096]; snprintf(buf, sizeof buf, "%s", spec);
    for (char *t = strtok(buf, ","); t; t = strtok(NULL, ",")) {
        unsigned a, s; unsigned long long v;
        if (sscanf(t, "%x:%u:%llx", &a, &s, &v) != 3) { fprintf(stderr, "bad poke %s\n", t); return -1; }
        u32 p = a & 0x1FFFFFFFu;
        for (unsigned b = 0; b < s; b++) mipsi_mem[p + b] = (u8)(v >> (8 * (s - 1 - b)));
    }
    return 0;
}

static u32 g_args[12]; static int g_nargs;

static u32 g_stub_v0[16], g_stub_addr[16]; static int g_nstub;
static int g_stub_regs[16][4];      /* registers logged per stub (default a0..a3) */
/* every stubbed call is logged into RDRAM (compared like all other memory): its address and
 * a0..a3, so a wrong argument still shows as a difference; log at STUBLOG (the colour
 * framebuffer page: nothing on the paths under test reads it): u32 count, then 20-byte entries */
#define STUBLOG 0x007E0000u
static void wr32(u32 p, u32 v) { mipsi_mem[p] = (u8)(v >> 24); mipsi_mem[p + 1] = (u8)(v >> 16); mipsi_mem[p + 2] = (u8)(v >> 8); mipsi_mem[p + 3] = (u8)v; }
static int stub_hook(MipsCpu *c, u32 addr, void *user)
{
    u32 n = (u32)mipsi_mem[STUBLOG] << 24 | (u32)mipsi_mem[STUBLOG + 1] << 16 | (u32)mipsi_mem[STUBLOG + 2] << 8 | mipsi_mem[STUBLOG + 3];
    if (n < 0x400) {
        u32 e = STUBLOG + 4 + 20 * n;
        wr32(e, addr);
        for (int r = 0; r < 4; r++) wr32(e + 4 + 4 * (u32)r, (u32)c->r[g_stub_regs[(int)(intptr_t)user][r]]);
        wr32(STUBLOG, n + 1);
    }
    c->r[2] = (u64)(s64)(s32)g_stub_v0[(int)(intptr_t)user];
    return 1;
}
static void set_stubs(const char *spec)
{
    for (int i = 0; i < g_nstub; i++) mipsi_del_hook(g_stub_addr[i]);
    g_nstub = 0;
    if (!spec) return;
    char b[512]; snprintf(b, sizeof b, "%s", spec);
    for (char *sq = NULL, *q = strtok_r(b, ",", &sq); q && g_nstub < 16; q = strtok_r(NULL, ",", &sq)) {
        u32 a = (u32)strtoul(q, NULL, 16) | 0x80000000u;
        char *c = strchr(q, ':');
        g_stub_addr[g_nstub] = a; g_stub_v0[g_nstub] = c ? (u32)strtoul(c + 1, NULL, 16) : 0;
        /* ADDR:V0:R.R.R.R  logged registers (an IPA callee's argument registers), default a0..a3 */
        static const char *const RN[32] = { "zero","at","v0","v1","a0","a1","a2","a3","t0","t1","t2","t3","t4","t5","t6","t7",
                                             "s0","s1","s2","s3","s4","s5","s6","s7","t8","t9","k0","k1","gp","sp","fp","ra" };
        for (int r = 0; r < 4; r++) g_stub_regs[g_nstub][r] = 4 + r;
        char *rl = c ? strchr(c + 1, ':') : NULL;
        if (rl) { int r = 0; char rb[64]; snprintf(rb, sizeof rb, "%s", rl + 1);
                  for (char *sv = NULL, *t = strtok_r(rb, ".", &sv); t && r < 4; t = strtok_r(NULL, ".", &sv))
                      for (int k = 0; k < 32; k++) if (!strcmp(t, RN[k])) { g_stub_regs[g_nstub][r++] = k; break; }
                  for (; r < 4; r++) g_stub_regs[g_nstub][r] = 0; }
        mipsi_set_hook(a, stub_hook, (void *)(intptr_t)g_nstub);
        g_nstub++;
    }
}

/* spin=N: the gfx task count 0x8002EB70 drops to 0 at its N-th read (REF) / at the first
 * host spin hook call (CAND) */
#define GFXCNT 0x0002EB70u
static int g_spin_n, g_spin_reads;
static void spin_rd(uint32_t phys, int sz, int fp)
{
    (void)fp;
    if (phys <= GFXCNT + 1 && phys + (u32)sz > GFXCNT && ++g_spin_reads >= g_spin_n) { mipsi_mem[GFXCNT] = 0; mipsi_mem[GFXCNT + 1] = 0; }
}
static int g_spin_calls;
static void spin_host(void)
{
    /* the RSP finishes: the count drops to 0; a wait that does not end after that is a port
     * error (e.g. reading the wrong address), not a hang of the oracle */
    if (++g_spin_calls > 1000) pp_fault("spin: the gfx-task wait does not end after the count dropped to 0", 0x8002EB70u);
    mipsi_mem[GFXCNT] = 0; mipsi_mem[GFXCNT + 1] = 0;
}

/* the last calls of the REF run (named on an INVALID line: which callee blocked / faulted) */
static u32 g_calls[32]; static int g_ncalls;
static u32 g_watch;   /* env ORACLE_LOAD_WATCH=ADDR (development): print each REF call of ADDR with its call site */
static void call_obs(MipsCpu *cpu, uint32_t target, uint32_t site, void *user)
{
    (void)cpu; (void)user;
    if (g_watch && target == g_watch) printf("WATCH call 0x%08X from site 0x%08X (call #%d)\n", target, site, g_ncalls);
    g_calls[g_ncalls++ & 31] = target;
}

static void case_run(Target *t, const char *dump, const char *pokes, int lineno)
{
    char path[1024]; expand(dump, path, sizeof path);
    if (load_dump(path)) { printf("SKIP %s line %d: %s missing\n", t->name, lineno, path); return; }
    memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_MEM_SIZE - GC_RDRAM_SIZE);
    if (pokes && apply_pokes(pokes)) return;
    if (g_nstub) wr32(STUBLOG, 0);
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);

    MipsCpu c; mipsi_init(&c);
    u32 sp = PP_STACK_TOP - 0x800;
    c.r[29] = (u64)(s64)(s32)sp;
    for (int i = 0; i < g_nargs && i < 4; i++) c.r[4 + i] = (u64)(s64)(s32)g_args[i];
    if (t->addr == 0x800AD4C8u && g_nargs >= 4) c.f[18] = g_args[3];   /* IPA: the tolerance in f18 */
    mipsi_cov = t->cov; mipsi_cov_lo = t->addr; mipsi_cov_n = t->size;
    g_spin_reads = 0; g_ncalls = 0;
    mipsi_rd_hook = g_spin_n ? spin_rd : NULL;
    mipsi_set_call_observer(call_obs, NULL);
    int rr = mipsi_call(&c, t->addr, 400000000ull);
    mipsi_set_call_observer(NULL, NULL);
    mipsi_rd_hook = NULL;
    mipsi_cov = NULL; mipsi_cov_n = 0;
    if (rr) {
        t->invalid++;
        printf("INVALID %s line %d: REF fault %s; last calls", t->name, lineno, c.fault_msg);
        for (int i = g_ncalls > 32 ? g_ncalls - 32 : 0; i < g_ncalls; i++) if (g_calls[i & 31] >= 0x80080000u) printf(" %08X", g_calls[i & 31]);
        printf("\n");
        return;
    }
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    u32 ref_v0 = (u32)c.r[2];
    long changed = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) changed += g_ref[i] != g_snap[i];

    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = PP_STACK_TOP - 0x800;
    race_load_spin_hook = g_spin_n ? spin_host : NULL; g_spin_calls = 0;
    jmp_buf jb; pp_fault_jmp = &jb;
    int cf = 0;
    volatile u32 c_v0 = 0;
    if (setjmp(jb) == 0) c_v0 = t->run(g_args); else cf = 1;
    pp_fault_jmp = NULL;
    race_load_spin_hook = NULL;
    long nd = 0; u32 first = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) if (mipsi_mem[i] != g_ref[i]) { if (!nd) first = i; nd++; }
    int rvd = !cf && t->retcmp && c_v0 != ref_v0;
    if (!cf && nd == 0 && !rvd) {
        t->pass++; t->changed += changed; if (changed) t->writes++;
        if (t->retcmp) { if (t->nret++ && ref_v0 != t->ret0) t->rvary = 1; if (t->nret == 1) t->ret0 = ref_v0; }
        if (g_verbose) printf("  ok   %s line %d: ROM changed %ld bytes, v0 %08X, %llu ROM insns\n", t->name, lineno, changed, ref_v0, c.icount);
    } else {
        t->fail++;
        if (rvd) printf("FAIL %s line %d: return value ref 0x%08X c 0x%08X\n", t->name, lineno, ref_v0, c_v0);
        if (!nd && !cf) return;
        printf("FAIL %s line %d (%s%s%s): %s%ld bytes differ, first 0x%08X snap/ref/c %02X/%02X/%02X\n", t->name, lineno, dump,
               pokes ? " " : "", pokes ? pokes : "", cf ? "C fault: " : "", nd, 0x80000000u | first,
               g_snap[first], g_ref[first], mipsi_mem[first]);
        if (cf) printf("    %s\n", pp_fault_msg);
        int shown = 0; u32 last = 0xFFFFFFFF;
        for (u32 i = 0; i < GC_RDRAM_SIZE && shown < 12; i++)
            if (mipsi_mem[i] != g_ref[i] && (i & ~3u) != last) {
                last = i & ~3u;
                printf("    %08X snap %02X%02X%02X%02X ref %02X%02X%02X%02X c %02X%02X%02X%02X\n", 0x80000000u | last,
                       g_snap[last], g_snap[last + 1], g_snap[last + 2], g_snap[last + 3],
                       g_ref[last], g_ref[last + 1], g_ref[last + 2], g_ref[last + 3],
                       mipsi_mem[last], mipsi_mem[last + 1], mipsi_mem[last + 2], mipsi_mem[last + 3]);
                shown++;
            }
    }
}

/*  return-value evidence, extended to thunks: no store outside the stack in
 * [lo, lo+size) and every jal goes to a callee that is itself pure the same way (scanned to
 * its first jr ra; depth-limited). The comparators 0x8009508C / 0x8008AD48 are such thunks of
 * strcmp 0x8008AD04: their only observable effect is the return value. */
static int pure_range(u32 lo, u32 size, int depth)
{
    for (u32 o = lo & 0x1FFFFFFFu, e = o + size; o < e; o += 4) {
        u32 w = (u32)g_snap[o] << 24 | (u32)g_snap[o + 1] << 16 | (u32)g_snap[o + 2] << 8 | g_snap[o + 3];
        u32 op = w >> 26, base = (w >> 21) & 31;
        if ((op >= 0x28 && op <= 0x2F) || op == 0x38 || op == 0x39 || op == 0x3C || op == 0x3D || op == 0x3F)
            if (base != 29) return 0;
        if (op == 0 && (w & 0x3F) == 9) return 0;                       /* jalr */
        if (op == 3) {
            if (depth >= 3) return 0;
            u32 tg = 0x80000000u | ((w & 0x03FFFFFFu) << 2), n = 0;
            while (n < 0x1000) { u32 q = (tg & 0x1FFFFFFFu) + n; n += 4;
                                 if (((u32)g_snap[q] << 24 | (u32)g_snap[q + 1] << 16 | (u32)g_snap[q + 2] << 8 | g_snap[q + 3]) == 0x03E00008u) { n += 4; break; } }
            if (!pure_range(tg, n, depth + 1)) return 0;
        }
    }
    return 1;
}
static int pure_rom(const Target *t) { return pure_range(t->addr, t->size, 0); }

static int is_cond_branch(u32 w)
{
    u32 op = w >> 26, rt = (w >> 16) & 31;
    if (op == 1) return rt <= 3 || (rt >= 16 && rt <= 19);
    if (op == 4 && ((w >> 21) & 31) == 0 && rt == 0) return 0;
    if (op >= 4 && op <= 7) return 1;
    if (op >= 20 && op <= 23) return 1;
    if (op == 17 && ((w >> 21) & 31) == 8) return 1;
    return 0;
}

static void coverage(Target *t, FILE *rep)
{
    int nb = 0, seen = 0, exec = 0, n = (int)(t->size / 4);
    for (int i = 0; i < n; i++) {
        if (t->cov[i] & 1) exec++;
        u32 o = (t->addr & 0x1FFFFFFFu) + 4 * (u32)i;
        u32 w = (u32)g_snap[o] << 24 | (u32)g_snap[o + 1] << 16 | (u32)g_snap[o + 2] << 8 | g_snap[o + 3];
        if (!is_cond_branch(w)) continue;
        nb++;
        int tk = (t->cov[i] & 2) != 0, nt = (t->cov[i] & 4) != 0;
        seen += tk + nt;
        if (rep && !(tk && nt))
            fprintf(rep, "%s 0x%08X %s\n", t->name, t->addr + 4 * (u32)i,
                    !(t->cov[i] & 1) ? "unexec" : !tk ? "never-taken" : "never-fallthrough");
    }
    printf("COVER %-12s 0x%08X branches %d outcomes %d/%d = %.1f%%  insns %d/%d\n", t->name, t->addr, nb, seen, 2 * nb,
           nb ? 100.0 * seen / (2 * nb) : 100.0, exec, n);
}

int main(int argc, char **argv)
{
    const char *cases = NULL, *only = NULL, *covrep = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "-x")) g_failfast = 1;
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "-c") && i + 1 < argc) covrep = argv[++i];
        else if (!strcmp(argv[i], "-i") && i + 1 < argc) {
            FILE *mf = fopen(argv[++i], "r");
            if (!mf) { perror(argv[i]); return 2; }
            char l[300]; unsigned a; char map[200];
            while (fgets(l, sizeof l, mf)) if (l[0] != '#' && sscanf(l, "%x %199s", &a, map) == 2) pp_set_ipa_map(0x80000000u | a, map);
            fclose(mf);
        }
        else cases = argv[i];
    }
    if (!cases) { fprintf(stderr, "usage: oracle_load CASEFILE [-i IPAFILE] [-f NAME] [-v] [-x] [-c covreport]\n"); return 2; }
    g_snap = malloc(PP_MEM_SIZE); g_ref = malloc(PP_MEM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_sp = PP_STACK_TOP;
    pp_prefer_ports = 0;
    if (getenv("ORACLE_LOAD_WATCH")) g_watch = (u32)strtoul(getenv("ORACLE_LOAD_WATCH"), NULL, 16);
    for (int i = 0; i < NT; i++) {
        T[i].cov = calloc(T[i].size / 4, 1);
        char m[256]; snprintf(m, sizeof m, "%s", T[i].ipa ? T[i].ipa : "");
        for (char *s = strtok(m, ";"); s; s = strtok(NULL, ";")) {
            unsigned a; char map[200];
            if (sscanf(s, "%x=%199s", &a, map) == 2) pp_set_ipa_map(0x80000000u | a, map);
        }
    }
    FILE *f = fopen(cases, "r");
    if (!f) { perror(cases); return 2; }
    char line[8192]; int ln = 0, nskip = 0;
    while (fgets(line, sizeof line, f)) {
        ln++;
        char *h = strchr(line, '#'); if (h) *h = 0;
        char name[64], dump[1024], ex[4][4096];
        memset(ex, 0, sizeof ex);
        int k = sscanf(line, "%63s %1023s %4095s %4095s %4095s %4095s", name, dump, ex[0], ex[1], ex[2], ex[3]);
        if (k < 2) continue;
        if (!selected(only, name)) continue;
        Target *t = find(name);
        if (!t) { printf("FAIL unknown target %s line %d\n", name, ln); continue; }
        const char *pk = NULL, *ag = NULL, *sb = NULL;
        g_spin_n = 0;
        for (int e = 0; e < 4 && e < k - 2; e++) {
            if (!strncmp(ex[e], "poke=", 5)) pk = ex[e] + 5;
            if (!strncmp(ex[e], "args=", 5)) ag = ex[e] + 5;
            if (!strncmp(ex[e], "stub=", 5)) sb = ex[e] + 5;
            if (!strncmp(ex[e], "spin=", 5)) g_spin_n = atoi(ex[e] + 5);
        }
        set_stubs(sb);
        g_nargs = 0;
        if (ag) { char ab[1024]; snprintf(ab, sizeof ab, "%s", ag);
                  for (char *q = strtok(ab, ","); q && g_nargs < 12; q = strtok(NULL, ","))
                      g_args[g_nargs++] = (u32)strtoul(q, NULL, 16); }
        int before = t->pass + t->fail + t->invalid;
        case_run(t, dump, pk, ln);
        if (t->pass + t->fail + t->invalid == before) nskip++;
        set_stubs(NULL);
        if (g_failfast && t->fail) { printf("FAIL (fail-fast) at line %d\n", ln); return 1; }
    }
    fclose(f);
    FILE *rep = covrep ? fopen(covrep, "w") : NULL;
    int bad = 0;
    for (int i = 0; i < NT; i++) {
        Target *t = &T[i];
        if (!selected(only, t->name)) continue;
        const char *ev = t->fail ? "FAIL" : !t->pass ? "UNTESTED" : t->writes || (t->rvary && pure_rom(t)) ? "VALIDATED" : "VACUOUS";
        printf("%-9s %-12s 0x%08X  %d/%d differentials identical, %d invalid, ROM wrote bytes in %d (sum %ld)%s\n", ev,
               t->name, t->addr, t->pass, t->pass + t->fail, t->invalid, t->writes, t->changed,
               t->retcmp && t->rvary ? ", return value varies" : "");
        coverage(t, rep);
        if (t->fail) bad = 1;
    }
    if (nskip) printf("SKIPPED %d case lines (dump missing)\n", nskip);
    if (rep) fclose(rep);
    return bad;
}
