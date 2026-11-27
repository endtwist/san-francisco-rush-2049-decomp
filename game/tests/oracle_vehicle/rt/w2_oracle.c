/* game/tests/oracle_vehicle/rt/w2_oracle.c — wave-2 vehicle oracle: a COPY of
 * game/runtime/test/oracle.c (wave 1, read-only; same verdict rules) with
 * three additions :
 *   1. case modes `capos` / `diros` = capture / direct with the libultra stub
 *      set active (OS_STUBS file, -s): listed OS entry points return 0
 *      immediately in mipsi (thread/message/interrupt/cache/DMA calls the
 *      user-mode interpreter cannot run). Lets top-level per-frame functions
 *      (countdown, race state machine, ...) act as capture parents. The stubs
 *      stay active for REF and for every ROM callee of CAND, so both sides
 *      see identical OS behaviour;
 *   2. W2_DIFF=1: print every differing byte range (orig / REF / CAND);
 *   2c. VACUOUS verdict: all differentials pass but REF changed no RDRAM byte
 *      in any of them and the function is void -> no evidence (counted with
 *      UNTESTED, never PASS); report.tsv gains a ref_changed column;
 *   4. case mode `entry NAME DUMP REGS [args=MAP]`: an emulator capture at a
 *      REAL function entry (tools/port2/vehicle/emu/w2cap.c): DUMP = 8 MB
 *      RDRAM, REGS = full register file at entry; REF gets that register
 *      file (stack moved to scratch, outgoing slots 0..11 replicated).
 *      `entryos` = the same with the OS stub set active;
 *      ${W2CAP} expands to $W2CAP (default /tmp/m64-w2-vehicle/cap);
 *   2b. captured calls replicate the caller's outgoing stack words 0..11
 *      (wave 1: 4..11), for IPA parameters passed in sp+0..12;
 *   3. W2_COV_DUMP: nothing here — line coverage comes from clang
 *      -fprofile-instr-generate builds (tools/port2/vehicle/mutate.py).
 * Original header follows.
 * ROM-vs-port differential oracle for every
 * function in the ported registry. Validation build only.
 *
 * Case file lines (game/tests/oracle/test/cases.txt, written by
 * tools/port/discover.py; ${ROOT} and ${M64CTL} are expanded from the
 * environment, default ROOT=. and M64CTL=/tmp/m64ctl):
 *   capture NAME DUMP PARENTHEX MAXHITS [SKIP] [args=MAP] [# comment]
 *       run ROM function PARENT (zero args) in mipsi on DUMP; every time the
 *       target NAME is entered (a REAL call: real args, real memory) do one
 *       differential, up to MAXHITS (after skipping SKIP hits);
 *   direct NAME DUMP ARG... (ints, f:<float>, d:<double>, *ADDR = word at ADDR)
 *       call the target directly on the dump state with explicit args.
 * One differential:
 *   REF  = the original ROM machine code of NAME in mipsi;
 *   CAND = the ported C (override if present, else generated). Isolation:
 *          every callee outside its file runs as ROM code (pp_prefer_ports=0)
 *          so a diff is attributable to this one function;
 *   PASS iff all 8 MB of RDRAM are byte-identical afterwards, the return value
 *   is identical (v0 masked to the C return width, or f0 bits) and neither
 *   side faulted. Stacks/shadow frames live in the scratch area above 8 MB,
 *   which is not compared.
 *   -x  also run the HAND port adapter (hand/hand_adapters.c) when one exists
 *       for the address and compare it with REF (and so with CAND): the
 *       generated-vs-hand cross-check. Informational; never gates.
 *   -n  also run CAND natively (pp_prefer_ports=1: ported callees run as C)
 *       and compare with REF. Informational; never gates.
 *
 * Per-function verdict: PASS (>=1 differential, all pass), FAIL (any fails),
 * UNTESTED (no case, dumps missing, or the parent never reached the target).
 * A FAIL listed in the known-failures file (-k) is KFAIL (does not gate); a
 * listed function that passes is reported as XPASS (remove it from the list).
 *
 * usage: oracle CASEFILE [-k known_failures.txt] [-a ipa_maps.txt]
 *                        [-r report.tsv] [-f NAME[,NAME...]] [-x] [-n] [-v] [-q]
 * exit: 0 iff no unexpected FAIL. */
#include "mipsi.h"
#include "pp_rt.h"
#include "pp_mem.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))
static uint8_t *g_snap, *g_ref;
static const PPPortInfo *g_info, *g_hand;
static int g_nested, g_hits, g_skip, g_max, g_pass, g_fail, g_verbose, g_quiet;
static int g_xcheck, g_native, g_hpass, g_hfail, g_npass, g_nfail, g_invalid;
static long g_changed_total;
static const char *g_case;
static uint32_t g_os_stubs[256]; static int g_nos;
/* debug: W2_TRACE=1 prints every jal/jalr the REF function itself executes
 * (call sites inside the target's own code) with a0..a2 */
static uint32_t g_trace_lo, g_trace_hi;
static void trace_obs(MipsCpu *c, uint32_t t, uint32_t site, void *u)
{
    (void)u;
    if (site >= g_trace_lo && site < g_trace_hi)
        printf("    REF call %08X from %08X a0=%08X a1=%08X a2=%08X\n", t, site, (uint32_t)c->r[4], (uint32_t)c->r[5], (uint32_t)c->r[6]);
}
static int os_stub_hook(MipsCpu *c, uint32_t a, void *u) { (void)a; (void)u; c->r[2] = 0; return 1; }
static void install_os_stubs(void) { for (int i = 0; i < g_nos; i++) mipsi_set_hook(g_os_stubs[i], os_stub_hook, NULL); }

/* ---- per-function aggregate ---------------------------------------------- */
typedef struct {
    int cases, nohit, skipped, pass, fail, hpass, hfail, npass, nfail, known, invalid;
    long changed;      /* w2: RDRAM bytes REF changed, summed over all differentials */
    char reason[200];
    char first_fail[240];
} FnStat;
static FnStat *g_stat;
static int stat_index(const PPPortInfo *p)
{
    for (int i = 0; i < pp_registry_count; i++) if (pp_registry[i] == p) return i;
    return -1;
}

static uint8_t *load_dump(const char *path)
{
    static char last[1024];
    static uint8_t *cache;
    if (cache && !strcmp(last, path)) return cache;
    gzFile f = gzopen(path, "rb");
    if (!f) return NULL;
    uint8_t *m = calloc(1, PP_MEM_SIZE);
    int n = gzread(f, m, GC_RDRAM_SIZE);
    gzclose(f);
    if (n != (int)GC_RDRAM_SIZE) { free(m); return NULL; }
    /* auto-detect word-swapped mupen dumps by the boot entry word */
    if (!(m[0x400] == 0x3C && m[0x401] == 0x08)) gc_deswap_words(m, GC_RDRAM_SIZE);
    free(cache);
    cache = m;
    snprintf(last, sizeof last, "%s", path);
    return m;
}

/* collect the target's args from a CPU at function entry (o32) */
static void args_from_cpu(const MipsCpu *c, const char *sig, PPArg *a)
{
    int slot = 0, nf = 0, fp_ok = 1;
    uint32_t sp = (uint32_t)c->r[29];
    for (int i = 0; sig[i]; i++) {
        char k = sig[i];
        a[i].k = k;
        if (k == 'd' || k == 'l') slot = (slot + 1) & ~1;
        if ((k == 'f' || k == 'd') && fp_ok && nf < 2) {
            int fr = 12 + 2 * nf;
            if (k == 'f') memcpy(&a[i].v.f, &c->f[fr], 4);
            else { uint64_t u = (uint64_t)c->f[fr + 1] << 32 | c->f[fr]; memcpy(&a[i].v.d, &u, 8); }
            nf++; slot += k == 'd' ? 2 : 1;
            continue;
        }
        fp_ok = 0;
        uint32_t w[2];
        int nw = k == 'd' || k == 'l' ? 2 : 1;
        for (int j = 0; j < nw; j++, slot++)
            w[j] = slot < 4 ? (uint32_t)c->r[4 + slot] : pp_ld_u32(sp + 4 * slot);
        if (k == 'i') a[i].v.i = w[0];
        else if (k == 'f') memcpy(&a[i].v.f, &w[0], 4);
        else { uint64_t u = (uint64_t)w[0] << 32 | w[1];
               if (k == 'd') memcpy(&a[i].v.d, &u, 8); else a[i].v.l = u; }
    }
}

static void cpu_from_args(MipsCpu *c, const char *sig, const PPArg *a)
{
    int slot = 0, nf = 0, fp_ok = 1;
    uint32_t sp = (uint32_t)c->r[29];
    for (int i = 0; sig[i]; i++) {
        char k = sig[i];
        if (k == 'd' || k == 'l') slot = (slot + 1) & ~1;
        if ((k == 'f' || k == 'd') && fp_ok && nf < 2) {
            int fr = 12 + 2 * nf;
            if (k == 'f') memcpy(&c->f[fr], &a[i].v.f, 4);
            else { uint64_t u; memcpy(&u, &a[i].v.d, 8); c->f[fr] = (uint32_t)u; c->f[fr + 1] = (uint32_t)(u >> 32); }
            nf++; slot += k == 'd' ? 2 : 1;
            continue;
        }
        fp_ok = 0;
        uint32_t w[2]; int nw = 1;
        if (k == 'i') w[0] = a[i].v.i;
        else if (k == 'f') memcpy(&w[0], &a[i].v.f, 4);
        else { uint64_t u; if (k == 'd') memcpy(&u, &a[i].v.d, 8); else u = a[i].v.l;
               w[0] = (uint32_t)(u >> 32); w[1] = (uint32_t)u; nw = 2; }
        for (int j = 0; j < nw; j++, slot++) {
            if (slot < 4) c->r[4 + slot] = SX(w[j]);
            else pp_st_u32(sp + 4 * slot, w[j]);
        }
    }
}

/* run one C implementation from the snapshot; compare with REF (g_ref,
 * ref CPU r). Returns 1 if identical. */
static int run_c(const PPPortInfo *impl, const PPArg *args, uint32_t sp, const MipsCpu *r,
                 long *ndiff_out, uint32_t *first_out, int *cfault_out, int *retok_out)
{
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = sp;
    jmp_buf jb;
    PPRet cr;
    memset(&cr, 0, sizeof cr);
    int cfault = 0;
    pp_fault_jmp = &jb;
    pp_port_reset();
    if (setjmp(jb) == 0) cr = pp_run_port(impl, args);
    else cfault = 1;
    pp_fault_jmp = NULL;
    long ndiff = 0; uint32_t first = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++)
        if (mipsi_mem[i] != g_ref[i]) { if (!ndiff) first = i; ndiff++; }
    if (ndiff && getenv("W2_DIFF")) {
        int shown = 0;
        for (uint32_t i = 0; i < GC_RDRAM_SIZE && shown < 40; i++) {
            if (mipsi_mem[i] == g_ref[i]) continue;
            uint32_t j = i; while (j < GC_RDRAM_SIZE && j < i + 32 && (mipsi_mem[j] != g_ref[j] || (j + 1 < GC_RDRAM_SIZE && mipsi_mem[j+1] != g_ref[j+1]))) j++;
            printf("    diff 0x%08X..+%u  orig:", 0x80000000u | i, j - i + 1);
            for (uint32_t k = i & ~3u; k <= j; k++) printf("%s%02X", (k & 3) ? "" : " ", g_snap[k]);
            printf("  REF:");
            for (uint32_t k = i & ~3u; k <= j; k++) printf("%s%02X", (k & 3) ? "" : " ", g_ref[k]);
            printf("  CAND:");
            for (uint32_t k = i & ~3u; k <= j; k++) printf("%s%02X", (k & 3) ? "" : " ", mipsi_mem[k]);
            printf("\n");
            i = j; shown++;
        }
    }
    int retok = 1;
    if (g_info->ret == 'i') {
        uint32_t m = g_info->rbits == 32 ? 0xFFFFFFFFu : (1u << g_info->rbits) - 1;
        retok = (((uint32_t)r->r[2] ^ cr.i) & m) == 0;
    } else if (g_info->ret == 'f') { uint32_t v; memcpy(&v, &cr.f, 4); retok = r->f[0] == v; }
    else if (g_info->ret == 'd') { uint64_t u = (uint64_t)r->f[1] << 32 | r->f[0], v; memcpy(&v, &cr.d, 8); retok = u == v; }
    if (!retok && getenv("W2_DIFF"))
        printf("    ret REF v0=%08X f0=%08X  CAND i=%08X f=%08X\n", (uint32_t)r->r[2], r->f[0], cr.i, *(uint32_t *)&cr.f);
    *ndiff_out = ndiff; *first_out = first; *cfault_out = cfault; *retok_out = retok;
    return !cfault && ndiff == 0 && retok;
}

/* one differential from the current memory state. `entry` (may be NULL) is
 * the CPU at the target's entry for captured calls: its full register file
 * is given to REF (covers IPA-passed registers too). */
static void differential(const MipsCpu *entry, const PPArg *args, uint32_t below_sp)
{
    char what[200];
    snprintf(what, sizeof what, "%s #%d", g_case, g_hits);
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    if (getenv("W2_PEEK")) {      /* debug: words at W2_PEEK=addr[,addr...] in the start state */
        char pk[256]; snprintf(pk, sizeof pk, "%s", getenv("W2_PEEK"));
        for (char *t = strtok(pk, ","); t; t = strtok(NULL, ","))
            printf("    peek 0x%08X = 0x%08X\n", (uint32_t)strtoul(t, 0, 16), pp_ld_u32((uint32_t)strtoul(t, 0, 16)));
    }
    uint32_t sp = (below_sp - 0x800) & ~7u;
    /* REF */
    MipsCpu r;
    if (entry) r = *entry; else mipsi_init(&r);
    r.r[29] = SX(sp);
    r.icount = 0;
    if (entry) {          /* replicate the caller's outgoing stack args */
        /* w2: words 0..3 too: -O3 IPA callees can take a parameter in the
         * caller's outgoing slot sp+0..12 (e.g. car_engine_sound_update reads sp+0) */
        for (int i = 0; i < 12; i++)
            pp_st_u32(sp + 4 * i, pp_ld_u32((uint32_t)entry->r[29] + 4 * i));
    } else cpu_from_args(&r, g_info->sig, args);
    if (getenv("W2_TRACE")) { g_trace_lo = g_info->addr; g_trace_hi = g_info->addr + (uint32_t)strtoul(getenv("W2_TRACE"), 0, 0); mipsi_set_call_observer(trace_obs, NULL); }
    int rr = mipsi_call(&r, g_info->addr, 200000000);
    if (getenv("W2_TRACE")) mipsi_set_call_observer(NULL, NULL);
    memcpy(g_ref, mipsi_mem, GC_RDRAM_SIZE);
    long changed = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++) changed += g_ref[i] != g_snap[i];
    /* the REF run must not leak into the C runs (they restore from g_snap,
     * whose scratch holds the replicated stack args) */
    long ndiff; uint32_t first; int cfault, retok;
    if (rr != 0) {
        /* the ROM itself faulted (mipsi limit, or the captured state is not
         * one the real game reaches): no evidence either way -> INVALID */
        g_invalid++;
        if (g_verbose) printf("  INVALID %s: REF fault %s\n", what, r.fault_msg);
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        return;
    }
    pp_prefer_ports = 0;
    int ok = run_c(g_info, args, sp, &r, &ndiff, &first, &cfault, &retok);
    g_changed_total += changed;
    if (ok) g_pass++; else g_fail++;
    if (!ok || g_verbose)
        printf("  %s %s: REF ok (%llu instr, %ld bytes changed)%s%s; diff %ld bytes%s%06X; ret %s\n",
               ok ? "PASS" : "FAIL", what, r.icount, changed,
               cfault ? "; CAND fault: " : "", cfault ? pp_fault_msg : "",
               ndiff, ndiff ? " first @0x80" : "", ndiff ? first : 0, retok ? "same" : "DIFFERENT");
    if (!ok) {
        int si = stat_index(g_info);
        if (si >= 0 && !g_stat[si].first_fail[0])
            snprintf(g_stat[si].first_fail, sizeof g_stat[si].first_fail, "%s: %s%sdiff %ld B ret %s",
                     what, cfault ? pp_fault_msg : "", cfault ? "; " : "", ndiff, retok ? "same" : "DIFFERENT");
    }
    if (g_xcheck && g_hand) {
        int hok = run_c(g_hand, args, sp, &r, &ndiff, &first, &cfault, &retok);
        if (hok) g_hpass++; else g_hfail++;
        if (!hok && g_verbose)
            printf("    HAND %s differs from REF: diff %ld bytes first @0x80%06X ret %s%s%s\n", g_hand->name,
                   ndiff, first, retok ? "same" : "DIFFERENT", cfault ? " fault: " : "", cfault ? pp_fault_msg : "");
    }
    if (g_native) {
        pp_prefer_ports = 1;
        int nok = run_c(g_info, args, sp, &r, &ndiff, &first, &cfault, &retok);
        pp_prefer_ports = 0;
        if (nok) g_npass++; else g_nfail++;
    }
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
}

/* IPA argument map (hand-supplied, from the decomp's documented register
 * parameters): comma list, one per C parameter: a0..a3 s0..s7 t0..t9 v0 v1
 * (GPR), f0..f31 (FPR, single), sp+N (word at entry sp+N), k:INT, kf:FLOAT */
static char g_argmap[256];
static const char *GPR[32] = { "zero","at","v0","v1","a0","a1","a2","a3","t0","t1","t2","t3","t4","t5","t6","t7",
                               "s0","s1","s2","s3","s4","s5","s6","s7","t8","t9","k0","k1","gp","sp","fp","ra" };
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
        else for (int r = 0; r < 32; r++) if (!strcmp(tok, GPR[r])) w = (uint32_t)c->r[r];
        a[i].k = sig[i];
        if (sig[i] == 'f') { if (isf) a[i].v.f = fv; else memcpy(&a[i].v.f, &w, 4); }
        else a[i].v.i = isf ? (uint32_t)fv : w;
    }
}

static int capture_hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)addr; (void)u;
    if (g_nested) return 0;
    if (g_skip > 0) { g_skip--; return 0; }
    g_nested = 1;
    PPArg a[16];
    if (g_argmap[0]) args_from_map(c, g_info->sig, a);
    else args_from_cpu(c, g_info->sig, a);
    g_hits++;
    differential(c, a, (uint32_t)c->r[29]);
    g_nested = 0;
    return g_hits >= g_max ? 2 : 0;
}

/* ${ROOT} / ${M64CTL} expansion */
static void expand(const char *in, char *out, size_t cap)
{
    const char *root = getenv("ROOT"), *m64 = getenv("M64CTL"), *w2c = getenv("W2CAP");
    if (!w2c) w2c = "/tmp/m64-w2-vehicle/cap";
    if (!root) root = ".";
    if (!m64) m64 = "/tmp/m64ctl";
    size_t o = 0;
    while (*in && o + 1 < cap) {
        const char *rep = NULL; size_t skip = 0;
        if (!strncmp(in, "${ROOT}", 7)) { rep = root; skip = 7; }
        else if (!strncmp(in, "${M64CTL}", 9)) { rep = m64; skip = 9; }
        else if (!strncmp(in, "${W2CAP}", 8)) { rep = w2c; skip = 8; }
        if (rep) { while (*rep && o + 1 < cap) out[o++] = *rep++; in += skip; }
        else out[o++] = *in++;
    }
    out[o] = 0;
}

static int in_filter(const char *filter, const char *name)
{
    if (!filter) return 1;
    size_t n = strlen(name);
    for (const char *p = filter; (p = strstr(p, name)); p += n)
        if ((p == filter || p[-1] == ',') && (p[n] == 0 || p[n] == ',')) return 1;
    return 0;
}

static void load_known(const char *path)
{
    FILE *f = path ? fopen(path, "r") : NULL;
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char name[128]; int off = 0;
        if (sscanf(line, "%127s %n", name, &off) < 1) continue;
        const PPPortInfo *p = pp_lookup_name(name);
        int si = p ? stat_index(p) : -1;
        if (si < 0) { fprintf(stderr, "known_failures: %s is not a ported function\n", name); continue; }
        g_stat[si].known = 1;
        snprintf(g_stat[si].reason, sizeof g_stat[si].reason, "%s", line + off);
        g_stat[si].reason[strcspn(g_stat[si].reason, "\n")] = 0;
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    const char *casefile = NULL, *known = NULL, *ipa = NULL, *report = NULL, *filter = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "-q")) g_quiet = 1;
        else if (!strcmp(argv[i], "-x")) g_xcheck = 1;
        else if (!strcmp(argv[i], "-n")) g_native = 1;
        else if (!strcmp(argv[i], "-k") && i + 1 < argc) known = argv[++i];
        else if (!strcmp(argv[i], "-a") && i + 1 < argc) ipa = argv[++i];
        else if (!strcmp(argv[i], "-r") && i + 1 < argc) report = argv[++i];
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) filter = argv[++i];
        else if (!strcmp(argv[i], "-s") && i + 1 < argc) {
            FILE *sf = fopen(argv[++i], "r"); char sl[256]; unsigned sa;
            while (sf && fgets(sl, sizeof sl, sf)) if (sl[0] != '#' && sscanf(sl, "%x", &sa) == 1 && g_nos < 256) g_os_stubs[g_nos++] = sa;
            if (sf) fclose(sf);
        }
        else if (!casefile) casefile = argv[i];
        else { fprintf(stderr, "unknown argument %s\n", argv[i]); return 2; }
    }
    if (!casefile) {
        fprintf(stderr, "usage: oracle CASEFILE [-s os_stubs] [-k known] [-a ipa_maps] [-r report.tsv] [-f names] [-x] [-n] [-v] [-q]\n");
        return 2;
    }
    g_snap = malloc(PP_MEM_SIZE);
    g_ref = malloc(PP_MEM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;                     /* one memory: ROM code, C ports, core accessors */
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_sp = PP_STACK_TOP;
    pp_prefer_ports = 0;
    pp_hand_install();                        /* hand adapters: -x cross-check, -n dispatch */
    g_stat = calloc((size_t)pp_registry_count + 1, sizeof *g_stat);
    load_known(known);
    if (ipa) {
        FILE *im = fopen(ipa, "r");
        unsigned a; char m[200];
        while (im && fscanf(im, "%x %199s", &a, m) == 2) pp_set_ipa_map(a, m);
        if (im) fclose(im);
    }
    FILE *cf = fopen(casefile, "r");
    if (!cf) { fprintf(stderr, "cannot open %s\n", casefile); return 2; }
    char raw[1400], line[2048];
    int cases = 0, skipped = 0, ndumps_missing = 0;
    long tot_pass = 0, tot_fail = 0, tot_invalid = 0;
    while (fgets(raw, sizeof raw, cf)) {
        if (raw[0] == '#' || raw[0] == '\n') continue;
        expand(raw, line, sizeof line);
        char mode[16], name[128], dump[1024];
        int off = 0;
        if (sscanf(line, "%15s %127s %1023s %n", mode, name, dump, &off) < 3) continue;
        if (!in_filter(filter, name)) continue;
        g_info = pp_lookup_name(name);
        if (!g_info) { if (!g_quiet) printf("CASE %s: not in the registry (ignored)\n", name); continue; }
        int si = stat_index(g_info);
        g_hand = g_xcheck ? pp_lookup_hand(g_info->addr) : NULL;
        uint8_t *d = load_dump(dump);
        if (!d) { g_stat[si].skipped++; skipped++; ndumps_missing++; continue; }
        static char cname[1300];
        const char *base = strrchr(dump, '/') ? strrchr(dump, '/') + 1 : dump;
        g_pass = g_fail = g_hits = g_hpass = g_hfail = g_npass = g_nfail = g_invalid = 0; g_changed_total = 0;
        memcpy(mipsi_mem, d, GC_RDRAM_SIZE);
        memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
        g_argmap[0] = 0;
        { char *am = strstr(line, "args="); if (am) sscanf(am + 5, "%255s", g_argmap); }
        int osm = !strcmp(mode, "capos") || !strcmp(mode, "diros") || !strcmp(mode, "entryos");
        if (osm && !g_nos) { fprintf(stderr, "%s case needs -s OS_STUBS\n", mode); return 2; }
        mipsi_clear_hooks();
        if (osm) install_os_stubs();
        if (!strcmp(mode, "capture") || !strcmp(mode, "capos")) {
            unsigned parent; int maxh = 4, skip = 0;
            sscanf(line + off, "%x %d %d", &parent, &maxh, &skip);
            snprintf(cname, sizeof cname, "%s<-%08X@%s", name, parent, base);
            g_case = cname; g_max = maxh; g_skip = skip;
            mipsi_set_hook(g_info->addr, capture_hook, NULL);
            MipsCpu c;
            mipsi_init(&c);
            mipsi_call(&c, parent, 300000000);
            mipsi_clear_hooks();
        } else if (!strncmp(mode, "entry", 5)) {
            char regs[1024]; regs[0] = 0;
            sscanf(line + off, "%1023s", regs);
            FILE *rf = fopen(regs, "r");
            if (!rf) { g_stat[si].skipped++; skipped++; ndumps_missing++; continue; }
            MipsCpu c; mipsi_init(&c);
            char k[16]; unsigned long long v;
            while (fscanf(rf, "%15s %llx", k, &v) == 2) {
                if (k[0] == 'r') c.r[atoi(k + 1)] = v;
                else if (k[0] == 'f') c.f[atoi(k + 1)] = (uint32_t)v;
                else if (!strcmp(k, "hi")) c.hi = v;
                else if (!strcmp(k, "lo")) c.lo = v;
            }
            fclose(rf);
            PPArg a[16];
            if (g_argmap[0]) args_from_map(&c, g_info->sig, a); else args_from_cpu(&c, g_info->sig, a);
            snprintf(cname, sizeof cname, "%s(entry)@%s", name, base);
            g_case = cname; g_hits = 1;
            differential(&c, a, PP_STACK_TOP);
            mipsi_clear_hooks();
        } else {
            PPArg a[16];
            char *p = line + off;
            int n = 0;
            for (char *tok = strtok(p, " \t\n"); tok && n < 16 && tok[0] != '#'; tok = strtok(NULL, " \t\n"), n++) {
                if (!strncmp(tok, "f:", 2)) { a[n].k = 'f'; a[n].v.f = strtof(tok + 2, 0); }
                else if (!strncmp(tok, "d:", 2)) { a[n].k = 'd'; a[n].v.d = strtod(tok + 2, 0); }
                else if (!strncmp(tok, "*", 1)) { a[n].k = 'i'; a[n].v.i = pp_ld_u32((uint32_t)strtoul(tok + 1, 0, 0)); }
                else { a[n].k = 'i'; a[n].v.i = (uint32_t)strtoll(tok, 0, 0); }
            }
            snprintf(cname, sizeof cname, "%s(direct)@%s", name, base);
            g_case = cname; g_hits = 1;
            differential(NULL, a, PP_STACK_TOP);
            mipsi_clear_hooks();
        }
        cases++;
        g_stat[si].cases++;
        if (g_pass + g_fail == 0) g_stat[si].nohit++;
        g_stat[si].pass += g_pass; g_stat[si].fail += g_fail;
        g_stat[si].hpass += g_hpass; g_stat[si].hfail += g_hfail;
        g_stat[si].npass += g_npass; g_stat[si].nfail += g_nfail; g_stat[si].invalid += g_invalid;
        tot_invalid += g_invalid;
        g_stat[si].changed += g_changed_total;
        if (!g_quiet || g_fail)
            printf("CASE %-58s %s  %d/%d differentials pass, REF changed %ld bytes total%s%s\n", g_case,
                   g_fail == 0 && g_pass > 0 ? "PASS" : (g_pass + g_fail == 0 ? (g_invalid ? "INVALID" : "NOHIT") : "FAIL"),
                   g_pass, g_pass + g_fail, g_changed_total, g_invalid ? " (+REF faults)" : "", g_hand ? " [hand]" : "");
        tot_pass += g_pass; tot_fail += g_fail;
    }
    fclose(cf);
    /* per-function verdicts */
    int npass = 0, nfail = 0, nkfail = 0, nunt = 0, nxpass = 0, nhand = 0, nhand_agree = 0, nvac = 0;
    long bytes_tested = 0;
    FILE *rep = report ? fopen(report, "w") : NULL;
    if (rep) fprintf(rep, "name\taddr\torigin\tverdict\tdiff_pass\tdiff_total\tcases\thand_pass\thand_total\tnative_pass\tnative_total\tinvalid\tnote\tref_changed\n");
    printf("\n== per-function verdicts (registry: %d ported functions) ==\n", pp_registry_count);
    for (int i = 0; i < pp_registry_count; i++) {
        const PPPortInfo *p = pp_registry[i];
        if (filter && !in_filter(filter, p->name)) continue;
        FnStat *s = &g_stat[i];
        const char *v;
        if (s->pass + s->fail == 0) { v = "UNTESTED"; nunt++; }
        /* w2: every differential passed but the ROM changed no RDRAM byte and
         * the function returns nothing: no evidence (an empty stub passes) */
        else if (s->fail == 0 && s->changed == 0 && p->ret == 'v') { v = "VACUOUS"; nunt++; nvac++; }
        else if (s->fail == 0) {
            /* a known failure whose failing contexts were skipped (dump
             * missing) is not evidence of a fix: plain PASS, no XPASS */
            if (s->known && !s->skipped) { v = "XPASS"; nxpass++; } else v = "PASS";
            npass++;
        }
        else if (s->known) { v = "KFAIL"; nkfail++; }
        else { v = "FAIL"; nfail++; }
        if (s->pass + s->fail) bytes_tested++;
        if (s->hpass + s->hfail) { nhand++; if (!s->hfail) nhand_agree++; }
        if (!strcmp(v, "FAIL") || !strcmp(v, "XPASS") || !strcmp(v, "KFAIL") || !strcmp(v, "VACUOUS") || g_verbose)
            printf("%-8s %-28s 0x%08X %d/%d  %s\n", v, p->name, p->addr, s->pass, s->pass + s->fail,
                   !strcmp(v, "KFAIL") ? s->reason : !strcmp(v, "XPASS") ? "listed in known_failures but passes: remove it" : s->first_fail);
        if (s->hpass + s->hfail)
            printf("XCHECK   %-28s 0x%08X hand port vs ROM/generated: %d/%d agree%s\n", p->name, p->addr,
                   s->hpass, s->hpass + s->hfail, s->hfail ? "  (DIVERGES)" : "");
        if (rep) fprintf(rep, "%s\t0x%08X\t%c\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%ld\n", p->name, p->addr, p->origin, v,
                         s->pass, s->pass + s->fail, s->cases, s->hpass, s->hpass + s->hfail, s->npass,
                         s->npass + s->nfail, s->invalid, s->known ? s->reason : s->first_fail, s->changed);
    }
    if (rep) fclose(rep);
    int total = npass + nfail + nkfail + nunt;
    printf("\nfunctions: %d ported | %d PASS (%d XPASS) | %d FAIL | %d KFAIL (known) | %d UNTESTED (%d VACUOUS) | coverage %d/%d = %.1f%%\n",
           total, npass, nxpass, nfail, nkfail, nunt, nvac, total - nunt, total, total ? 100.0 * (total - nunt) / total : 0.0);
    printf("differentials: %ld pass, %ld fail, %ld invalid (REF faulted); %d cases run, %d case lines skipped (dump missing)\n",
           tot_pass, tot_fail, tot_invalid, cases, skipped);
    if (g_xcheck) printf("hand-port cross-check: %d functions compared, %d agree on every input\n", nhand, nhand_agree);
    (void)bytes_tested; (void)ndumps_missing;
    if (cases == 0) { printf("SKIP: no oracle case could run (all dumps missing)\n"); return 0; }
    if (nfail) { printf("FAIL ported oracle: %d unexpected FAIL (not in known_failures)\n", nfail); return 1; }
    printf("PASS ported oracle: %d/%d functions pass, %d known failures, %d untested\n", npass, total, nkfail, nunt);
    return 0;
}
