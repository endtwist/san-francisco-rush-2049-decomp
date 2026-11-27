/* coverage/1/tools/covtool.c — coverage-guided CASE SELECTION for the ported
 * oracle (game/tests/oracle/coverage/1). A copy of rt/oracle.c's differential
 * machinery (identical case semantics: capture/direct, REF = ROM in mipsi,
 * CAND = port with callees as ROM) linked against port objects built with
 * -fprofile-instr-generate. For each candidate case line it runs the same
 * differentials the oracle would and reports how many NEW instrumented C
 * counters (of the target's file) the valid differentials hit, so a caller
 * can keep only lines that add coverage. Never gates; the oracle is the test.
 *   covtool CASEFILE [-a ipa_maps] [-v]
 * out per line: SEL <n> <newctr> <pass> <fail> <invalid> <totctr> <candfaults> <refwild> | <line>
 * (counter set is reset whenever the target NAME changes between lines). */
#include "mipsi.h"
#include "pp_rt.h"
#include "pp_mem.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../../../../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

static void differential(const MipsCpu *entry, const PPArg *args, uint32_t below_sp);
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))
static uint8_t *g_snap, *g_ref;
static const PPPortInfo *g_info, *g_hand;
static int g_nested, g_hits, g_skip, g_max, g_pass, g_fail, g_verbose, g_quiet;
static int g_xcheck, g_native, g_hpass, g_hfail, g_npass, g_nfail, g_invalid;
static long g_changed_total;
static const char *g_case;
static int g_cfault_n, g_wild_n;   /* covtool: CAND faults / REF unmapped writes */

/* ---- per-function aggregate ---------------------------------------------- */
typedef struct {
    int cases, nohit, skipped, pass, fail, hpass, hfail, npass, nfail, known, invalid;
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
    g_cfault_n += cfault;
    long ndiff = 0; uint32_t first = 0;
    for (uint32_t i = 0; i < GC_RDRAM_SIZE; i++)
        if (mipsi_mem[i] != g_ref[i]) { if (!ndiff) first = i; ndiff++;
            if (g_verbose > 1 && ndiff <= 24) printf("    diff @0x%08X before %02X REF %02X CAND %02X\n", 0x80000000u | i, g_snap[i], g_ref[i], mipsi_mem[i]); }
    int retok = 1;
    if (g_info->ret == 'i') {
        uint32_t m = g_info->rbits == 32 ? 0xFFFFFFFFu : (1u << g_info->rbits) - 1;
        retok = (((uint32_t)r->r[2] ^ cr.i) & m) == 0;
    } else if (g_info->ret == 'f') { uint32_t v; memcpy(&v, &cr.f, 4); retok = r->f[0] == v; }
    else if (g_info->ret == 'd') { uint64_t u = (uint64_t)r->f[1] << 32 | r->f[0], v; memcpy(&v, &cr.d, 8); retok = u == v; }
    *ndiff_out = ndiff; *first_out = first; *cfault_out = cfault; *retok_out = retok;
    return !cfault && ndiff == 0 && retok;
}

/* one differential from the current memory state. `entry` (may be NULL) is
 * the CPU at the target's entry for captured calls: its full register file
 * is given to REF (covers IPA-passed registers too). */
static void differential_orig(const MipsCpu *entry, const PPArg *args, uint32_t below_sp)
{
    char what[200];
    snprintf(what, sizeof what, "%s #%d", g_case, g_hits);
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    uint32_t sp = (below_sp - 0x800) & ~7u;
    /* REF */
    MipsCpu r;
    if (entry) r = *entry; else mipsi_init(&r);
    r.r[29] = SX(sp);
    r.icount = 0;
    if (entry) {          /* replicate the caller's outgoing stack args */
        for (int i = 4; i < 12; i++)
            pp_st_u32(sp + 4 * i, pp_ld_u32((uint32_t)entry->r[29] + 4 * i));
    } else cpu_from_args(&r, g_info->sig, args);
    int rr = mipsi_call(&r, g_info->addr, 200000000);
    if (r.mmio_writes) g_wild_n++;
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
    const char *root = getenv("ROOT"), *m64 = getenv("M64CTL");
    if (!root) root = ".";
    if (!m64) m64 = "/tmp/m64ctl";
    size_t o = 0;
    while (*in && o + 1 < cap) {
        const char *rep = NULL; size_t skip = 0;
        if (!strncmp(in, "${ROOT}", 7)) { rep = root; skip = 7; }
        else if (!strncmp(in, "${M64CTL}", 9)) { rep = m64; skip = 9; }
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


/* ---- instrumented counters (clang -fprofile-instr-generate runtime) ---- */
extern char *__llvm_profile_begin_counters(void);
extern char *__llvm_profile_end_counters(void);
static uint8_t *g_seen;
static size_t g_nctr;
static uint64_t *ctrs(void) { return (uint64_t *)__llvm_profile_begin_counters(); }
static long g_new;
static void cov_reset(void) { memset(g_seen, 0, g_nctr); memset(ctrs(), 0, g_nctr * 8); }
static void cov_collect(void)
{
    uint64_t *c = ctrs();
    for (size_t i = 0; i < g_nctr; i++) if (c[i] && !g_seen[i]) { g_seen[i] = 1; g_new++; }
}
static long cov_total(void) { long n = 0; for (size_t i = 0; i < g_nctr; i++) n += g_seen[i]; return n; }

/* differential: as oracle's, plus counter accounting of the CAND run only
 * (counters zeroed before CAND; harvested only if REF was valid). */
static void differential(const MipsCpu *entry, const PPArg *args, uint32_t below_sp)
{
    memset(ctrs(), 0, g_nctr * 8);
    int inv0 = g_invalid;
    differential_orig(entry, args, below_sp);
    if (g_invalid == inv0) cov_collect();
    memset(ctrs(), 0, g_nctr * 8);
}

int main(int argc, char **argv)
{
    const char *casefile = NULL, *ipa = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "-vv")) g_verbose = 2;
        else if (!strcmp(argv[i], "-a") && i + 1 < argc) ipa = argv[++i];
        else if (!casefile) casefile = argv[i];
    }
    if (!casefile) { fprintf(stderr, "usage: covtool CASEFILE [-a ipa_maps] [-v]\n"); return 2; }
    g_quiet = 1;
    g_nctr = (size_t)(__llvm_profile_end_counters() - __llvm_profile_begin_counters()) / 8;
    g_seen = calloc(g_nctr + 1, 1);
    g_snap = malloc(PP_MEM_SIZE); g_ref = malloc(PP_MEM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem; pp_scratch = mipsi_mem + GC_RDRAM_SIZE; pp_sp = PP_STACK_TOP; pp_prefer_ports = 0;
    pp_hand_install();
    g_stat = calloc((size_t)pp_registry_count + 1, sizeof *g_stat);
    if (ipa) { FILE *im = fopen(ipa, "r"); unsigned a; char m[200];
        while (im && fscanf(im, "%x %199s", &a, m) == 2) pp_set_ipa_map(a, m); if (im) fclose(im); }
    FILE *cf = fopen(casefile, "r");
    if (!cf) { fprintf(stderr, "cannot open %s\n", casefile); return 2; }
    char raw[1400], line[2048], last[128] = "";
    int n = 0;
    while (fgets(raw, sizeof raw, cf)) {
        if (raw[0] == '#' || raw[0] == '\n') continue;
        raw[strcspn(raw, "\n")] = 0;
        expand(raw, line, sizeof line);
        char mode[16], name[128], dump[1024]; int off = 0;
        if (sscanf(line, "%15s %127s %1023s %n", mode, name, dump, &off) < 3) continue;
        n++;
        g_info = pp_lookup_name(name);
        if (!g_info) { printf("SEL %d -1 0 0 0 0 0 0 | %s\n", n, raw); continue; }
        if (strcmp(name, last)) { cov_reset(); snprintf(last, sizeof last, "%s", name); }
        g_hand = NULL;
        uint8_t *d = load_dump(dump);
        if (!d) { printf("SEL %d -2 0 0 0 %ld 0 0 | %s\n", n, cov_total(), raw); fflush(stdout); continue; }
        static char cname[1300];
        g_pass = g_fail = g_hits = g_invalid = 0; g_new = 0; g_cfault_n = g_wild_n = 0;
        memcpy(mipsi_mem, d, GC_RDRAM_SIZE);
        memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
        g_argmap[0] = 0;
        { char *am = strstr(line, "args="); if (am) sscanf(am + 5, "%255s", g_argmap); }
        if (!strcmp(mode, "capture")) {
            unsigned parent; int maxh = 4, skip = 0;
            sscanf(line + off, "%x %d %d", &parent, &maxh, &skip);
            snprintf(cname, sizeof cname, "%s<-%08X", name, parent);
            g_case = cname; g_max = maxh; g_skip = skip;
            mipsi_clear_hooks(); mipsi_set_hook(g_info->addr, capture_hook, NULL);
            MipsCpu c; mipsi_init(&c); mipsi_call(&c, parent, 300000000); mipsi_clear_hooks();
        } else {
            PPArg a[16]; char *p = line + off; int k = 0;
            for (char *tok = strtok(p, " \t\n"); tok && k < 16 && tok[0] != '#'; tok = strtok(NULL, " \t\n"), k++) {
                if (!strncmp(tok, "f:", 2)) { a[k].k = 'f'; a[k].v.f = strtof(tok + 2, 0); }
                else if (!strncmp(tok, "d:", 2)) { a[k].k = 'd'; a[k].v.d = strtod(tok + 2, 0); }
                else if (tok[0] == '*') { a[k].k = 'i'; a[k].v.i = pp_ld_u32((uint32_t)strtoul(tok + 1, 0, 0)); }
                else { a[k].k = 'i'; a[k].v.i = (uint32_t)strtoll(tok, 0, 0); }
            }
            snprintf(cname, sizeof cname, "%s(direct)", name);
            g_case = cname; g_hits = 1;
            differential(NULL, a, PP_STACK_TOP);
        }
        printf("SEL %d %ld %d %d %d %ld %d %d | %s\n", n, g_new, g_pass, g_fail, g_invalid, cov_total(), g_cfault_n, g_wild_n, raw);
        fflush(stdout);
    }
    return 0;
}
