/* game/tests/oracle_ui/support/oracle_w2.c — COPY of game/runtime/test/oracle.c
 * (wave 1 owns that file; copied read-only) with one addition for wave 2:
 *   entry NAME DUMP REGS [args=MAP]
 *       DUMP is an 8 MB RDRAM image captured AT THE ENTRY of NAME in a real game
 *       session (tools/port2/ui/emu/w2cap.c: debugger breakpoint), REGS the full
 *       CPU register file at that instant; REF gets that exact register file,
 *       CAND its arguments (o32, or MAP for IPA register parameters). Stacks run in
 *       the scratch area (the caller's outgoing stack args are replicated), so the
 *       comparison covers all 8 MB exactly as for capture lines.
 * and (cleanup lane C1, references/boot-and-threads.md) the shared oracle's poke= / patch= state edits on direct lines.
 * Everything else is unchanged from the wave-1 oracle:
 *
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
            /* register args also go to their home slots: IPA functions such as
             * prompt_box_text_draw read their parameters from the caller's sp+0/sp+4 */
            if (slot < 4) { c->r[4 + slot] = SX(w[j]); pp_st_u32(sp + 4 * slot, w[j]); }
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
static char g_argmap[256];
static const char *GPR[32];
static void differential(const MipsCpu *entry, const PPArg *args, uint32_t below_sp)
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
    } else {
        cpu_from_args(&r, g_info->sig, args);
        /* direct case with args=MAP (IPA register / caller-stack parameters): REF gets the
         * same argument values in the mapped registers / entry-sp words */
        if (g_argmap[0]) {
            char buf[256]; snprintf(buf, sizeof buf, "%s", g_argmap);
            int i = 0;
            for (char *tok = strtok(buf, ","); tok && g_info->sig[i]; tok = strtok(NULL, ","), i++) {
                uint32_t w;
                if (args[i].k == 'f') memcpy(&w, &args[i].v.f, 4); else w = args[i].v.i;
                if (!strncmp(tok, "k:", 2) || !strncmp(tok, "kf:", 3)) continue;
                if (!strncmp(tok, "sp+", 3)) { pp_st_u32(sp + (uint32_t)strtoul(tok + 3, 0, 0), w); continue; }
                if (tok[0] == 'f' && tok[1] >= '0' && tok[1] <= '9') { r.f[atoi(tok + 1)] = w; continue; }
                for (int k = 0; k < 32; k++) if (!strcmp(tok, GPR[k])) r.r[k] = SX(w);
            }
        }
    }
    int rr = mipsi_call(&r, g_info->addr, 200000000);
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
    if (!root) root = ".";
    if (!m64) m64 = "/tmp/m64ctl";
    if (!w2c) w2c = "/tmp/m64-w2-ui/cap";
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

/* poke= / patch= on direct lines (cleanup lane C1, references/boot-and-threads.md): the same state edits as the shared oracle
 * (game/runtime/test/oracle.c opt / apply_poke / parse_ops+apply_ops, copied), applied to the loaded
 * dump before the differential so REF and CAND start from the edited memory (a patched ROM callee is
 * code in RDRAM: both sides run it). Order as there: poke= first, then patch=. Before, this copy
 * ignored both, so a direct line that relies on them (profile_ctrl_config_set's logging stub at 0x800A2504)
 * ran an unedited state here while the evidence stage ran the edited one. */
static int line_opt(const char *line, const char *key, char *out, size_t cap)
{
    const char *p = line;
    size_t kl = strlen(key);
    while ((p = strstr(p, key))) {
        if (p == line || p[-1] == ' ' || p[-1] == '\t') {
            char fmt[16]; snprintf(fmt, sizeof fmt, "%%%zus", cap - 1);
            out[0] = 0; sscanf(p + kl, fmt, out);
            return 1;
        }
        p += kl;
    }
    out[0] = 0;
    return 0;
}
static void apply_poke_w2(const char *line)
{
    static char buf[65536];
    if (!line_opt(line, "poke=", buf, sizeof buf)) return;
    char *save = NULL;
    for (char *t = strtok_r(buf, ",", &save); t; t = strtok_r(NULL, ",", &save)) {
        char f[5][64]; int nf = 0;
        char tmp[256]; snprintf(tmp, sizeof tmp, "%s", t);
        char *s2 = NULL;
        for (char *x = strtok_r(tmp, ":", &s2); x && nf < 5; x = strtok_r(NULL, ":", &s2)) snprintf(f[nf++], 64, "%s", x);
        if (nf < 2) continue;
        int wave2 = nf >= 3 && !(f[2][1] == 0 && strchr("bhwf", f[2][0]));
        if (!wave2) {
            uint32_t a = (uint32_t)strtoul(f[0], 0, 16);
            char k = nf >= 3 ? f[2][0] : 'w';
            if (k == 'f') { float fv = strtof(f[1], 0); uint32_t u; memcpy(&u, &fv, 4); pp_st_u32(a, u); }
            else { uint32_t v = (uint32_t)strtoul(f[1], 0, 0);
                   if (k == 'b') pp_st_u8(a, (uint8_t)v); else if (k == 'h') pp_st_u16(a, (uint16_t)v); else pp_st_u32(a, v); }
        } else {
            unsigned long ad = strtoul(f[0], 0, 0); int sz = (int)strtol(f[1], 0, 0);
            unsigned long v = strtoul(f[2], 0, 0), cnt = nf >= 4 ? strtoul(f[3], 0, 0) : 1, stride = nf >= 5 ? strtoul(f[4], 0, 0) : 0;
            for (unsigned long k = 0; k < cnt; k++, ad += stride) {
                if (sz == 1) pp_st_u8((uint32_t)ad, (u8)v); else if (sz == 2) pp_st_u16((uint32_t)ad, (u16)v);
                else pp_st_u32((uint32_t)ad, (u32)v);
            }
        }
    }
}
static void apply_patch_w2(const char *line)
{
    static char buf[65536];
    if (!line_opt(line, "patch=", buf, sizeof buf)) return;
    char *save = NULL;
    for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
        char k = tok[0];
        char *q = strchr(tok, ':'); if (!q) continue;
        uint32_t a = (uint32_t)strtoul(q + 1, &q, 16), v; if (*q != ':') continue;
        if (k == 'f') { float f = strtof(q + 1, 0); memcpy(&v, &f, 4); k = 'w'; }
        else v = (uint32_t)strtoul(q + 1, 0, 16);
        if (k == 'w') pp_st_u32(a, v); else if (k == 'h') pp_st_u16(a, (uint16_t)v); else if (k == 'b') pp_st_u8(a, (uint8_t)v);
    }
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
        else if (!casefile) casefile = argv[i];
        else { fprintf(stderr, "unknown argument %s\n", argv[i]); return 2; }
    }
    if (!casefile) {
        fprintf(stderr, "usage: oracle CASEFILE [-k known] [-a ipa_maps] [-r report.tsv] [-f names] [-x] [-n] [-v] [-q]\n");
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
        if (!d) { g_stat[si].skipped++; skipped++; ndumps_missing++;
                  if (getenv("W2UI_SHOW_SKIPS")) fprintf(stderr, "skip (dump unreadable): %s\n", dump); continue; }
        static char cname[1300];
        const char *base = strrchr(dump, '/') ? strrchr(dump, '/') + 1 : dump;
        g_pass = g_fail = g_hits = g_hpass = g_hfail = g_npass = g_nfail = g_invalid = 0; g_changed_total = 0;
        memcpy(mipsi_mem, d, GC_RDRAM_SIZE);
        memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
        g_argmap[0] = 0;
        { char *am = strstr(line, "args="); if (am) sscanf(am + 5, "%255s", g_argmap); }
        if (!strcmp(mode, "capture")) {
            unsigned parent; int maxh = 4, skip = 0;
            sscanf(line + off, "%x %d %d", &parent, &maxh, &skip);
            snprintf(cname, sizeof cname, "%s<-%08X@%s", name, parent, base);
            g_case = cname; g_max = maxh; g_skip = skip;
            mipsi_clear_hooks();
            mipsi_set_hook(g_info->addr, capture_hook, NULL);
            MipsCpu c;
            mipsi_init(&c);
            mipsi_call(&c, parent, 300000000);
            mipsi_clear_hooks();
        } else if (!strcmp(mode, "entry")) {
            char regs[1024]; regs[0] = 0;
            sscanf(line + off, "%1023s", regs);
            FILE *rf = fopen(regs, "r");
            if (!rf) { g_stat[si].skipped++; skipped++; continue; }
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
        } else {
            PPArg a[16];
            apply_poke_w2(line);           /* before the strtok below cuts the line */
            apply_patch_w2(line);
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
        }
        cases++;
        g_stat[si].cases++;
        if (g_pass + g_fail == 0) g_stat[si].nohit++;
        g_stat[si].pass += g_pass; g_stat[si].fail += g_fail;
        g_stat[si].hpass += g_hpass; g_stat[si].hfail += g_hfail;
        g_stat[si].npass += g_npass; g_stat[si].nfail += g_nfail; g_stat[si].invalid += g_invalid;
        tot_invalid += g_invalid;
        if (!g_quiet || g_fail)
            printf("CASE %-58s %s  %d/%d differentials pass, REF changed %ld bytes total%s%s\n", g_case,
                   g_fail == 0 && g_pass > 0 ? "PASS" : (g_pass + g_fail == 0 ? (g_invalid ? "INVALID" : "NOHIT") : "FAIL"),
                   g_pass, g_pass + g_fail, g_changed_total, g_invalid ? " (+REF faults)" : "", g_hand ? " [hand]" : "");
        tot_pass += g_pass; tot_fail += g_fail;
    }
    fclose(cf);
    /* per-function verdicts */
    int npass = 0, nfail = 0, nkfail = 0, nunt = 0, nxpass = 0, nhand = 0, nhand_agree = 0;
    long bytes_tested = 0;
    FILE *rep = report ? fopen(report, "w") : NULL;
    if (rep) fprintf(rep, "name\taddr\torigin\tverdict\tdiff_pass\tdiff_total\tcases\thand_pass\thand_total\tnative_pass\tnative_total\tinvalid\tnote\n");
    printf("\n== per-function verdicts (registry: %d ported functions) ==\n", pp_registry_count);
    for (int i = 0; i < pp_registry_count; i++) {
        const PPPortInfo *p = pp_registry[i];
        if (filter && !in_filter(filter, p->name)) continue;
        FnStat *s = &g_stat[i];
        const char *v;
        if (s->pass + s->fail == 0) { v = "UNTESTED"; nunt++; }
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
        if (!strcmp(v, "FAIL") || !strcmp(v, "XPASS") || !strcmp(v, "KFAIL") || g_verbose)
            printf("%-8s %-28s 0x%08X %d/%d  %s\n", v, p->name, p->addr, s->pass, s->pass + s->fail,
                   !strcmp(v, "KFAIL") ? s->reason : !strcmp(v, "XPASS") ? "listed in known_failures but passes: remove it" : s->first_fail);
        if (s->hpass + s->hfail)
            printf("XCHECK   %-28s 0x%08X hand port vs ROM/generated: %d/%d agree%s\n", p->name, p->addr,
                   s->hpass, s->hpass + s->hfail, s->hfail ? "  (DIVERGES)" : "");
        if (rep) fprintf(rep, "%s\t0x%08X\t%c\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n", p->name, p->addr, p->origin, v,
                         s->pass, s->pass + s->fail, s->cases, s->hpass, s->hpass + s->hfail, s->npass,
                         s->npass + s->nfail, s->invalid, s->known ? s->reason : s->first_fail);
    }
    if (rep) fclose(rep);
    int total = npass + nfail + nkfail + nunt;
    printf("\nfunctions: %d ported | %d PASS (%d XPASS) | %d FAIL | %d KFAIL (known) | %d UNTESTED | coverage %d/%d = %.1f%%\n",
           total, npass, nxpass, nfail, nkfail, nunt, total - nunt, total, total ? 100.0 * (total - nunt) / total : 0.0);
    printf("differentials: %ld pass, %ld fail, %ld invalid (REF faulted); %d cases run, %d case lines skipped (dump missing)\n",
           tot_pass, tot_fail, tot_invalid, cases, skipped);
    if (g_xcheck) printf("hand-port cross-check: %d functions compared, %d agree on every input\n", nhand, nhand_agree);
    (void)bytes_tested; (void)ndumps_missing;
    if (cases == 0) { printf("SKIP: no oracle case could run (all dumps missing)\n"); return 0; }
    if (nfail) { printf("FAIL ported oracle: %d unexpected FAIL (not in known_failures)\n", nfail); return 1; }
    printf("PASS ported oracle: %d/%d functions pass, %d known failures, %d untested\n", npass, total, nkfail, nunt);
    return 0;
}
