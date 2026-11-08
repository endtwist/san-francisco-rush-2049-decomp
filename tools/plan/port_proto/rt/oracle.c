/* oracle.c — ROM-vs-port differential oracle for port.py output.
 *
 * For each case line (from a case file):
 *   capture NAME DUMP PARENT MAXHITS [SKIP]
 *       run ROM function PARENT (zero args) in mipsi on DUMP; every time the
 *       target NAME is entered (a REAL call with real args + real memory) do
 *       one differential, up to MAXHITS (after skipping SKIP hits);
 *   direct NAME DUMP ARG... (ints, or f:<float>)
 *       call the target directly on the dump state with explicit args.
 * One differential:
 *   REF  = the original ROM machine code of NAME in mipsi;
 *   CAND = the port.py C (callees not in its file run as ROM code via mipsi);
 *   PASS iff all 8 MB of RDRAM are byte-identical afterwards and the return
 *   value is identical (v0 masked to the C return width, or f0 bits), and
 *   neither side faulted. Stacks/shadow frames live in the scratch area
 *   above 8 MB: the caller's frames (at/above the caller's sp: outputs via
 *   pointers to caller locals) ARE compared; the callee's own frame and
 *   everything below it are not.
 *   Every differential is then repeated from the same state with each byte
 *   the natural REF run wrote XOR-poisoned (dump states are often idempotent:
 *   the outputs are already in memory); that rerun must pass too (or be
 *   inconclusive if the poisoned state sends REF or CAND through a wild pointer).
 * Output: one line per differential + a summary line per case. */
#include "mipsi.h"
#include "pp_rt.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

extern const PPPortInfo *pp_registry[];
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];
extern long pp_rom_calls;

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))
static uint8_t *g_snap, *g_ref, *g_orig, *g_wmap;
static uint32_t g_cmp_hi, g_stk_lo;
static long g_poison_runs, g_poison_inconclusive;
static const PPPortInfo *g_info;
static int g_nested, g_hits, g_skip, g_max, g_pass, g_fail, g_verbose;
static long g_changed_total;
static const char *g_case;

static const PPPortInfo *lookup(const char *name)
{
    for (int i = 0; pp_registry[i]; i++)
        if (!strcmp(pp_registry[i]->name, name)) return pp_registry[i];
    return NULL;
}

static uint8_t *load_dump(const char *path)
{
    static char last[1024];
    static uint8_t *cache;
    if (cache && !strcmp(last, path)) return cache;
    gzFile f = gzopen(path, "rb");
    if (!f) return NULL;
    uint8_t *m = calloc(1, MIPSI_MEM_SIZE);
    int n = gzread(f, m, MIPSI_RAM_SIZE);
    gzclose(f);
    if (n != (int)MIPSI_RAM_SIZE) { free(m); return NULL; }
    /* auto-detect word-swapped mupen dumps by the boot entry word */
    if (!(m[0x400] == 0x3C && m[0x401] == 0x08)) {
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) {
            uint8_t t0 = m[i], t1 = m[i + 1];
            m[i] = m[i + 3]; m[i + 1] = m[i + 2]; m[i + 2] = t1; m[i + 3] = t0;
        }
    }
    free(cache);
    cache = m;
    snprintf(last, sizeof last, "%s", path);
    return m;
}

/* collect the target's args from a CPU at function entry (o32) */
static int args_from_cpu(const MipsCpu *c, const char *sig, PPArg *a)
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
        int nw = (k == 'd' || k == 'l') ? 2 : 1;
        for (int j = 0; j < nw; j++, slot++)
            w[j] = slot < 4 ? (uint32_t)c->r[4 + slot] : pp_ld_u32(sp + 4 * slot);
        if (k == 'i') a[i].v.i = w[0];
        else if (k == 'f') memcpy(&a[i].v.f, &w[0], 4);
        else { uint64_t u = (uint64_t)w[0] << 32 | w[1];
               if (k == 'd') memcpy(&a[i].v.d, &u, 8); else a[i].v.l = u; }
    }
    return (int)strlen(sig);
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

/* One REF-vs-CAND run from the current memory state (restored afterwards).
 * `entry` (may be NULL) is the CPU at the target's entry for captured calls:
 * its full register file is given to REF (covers IPA-passed registers too).
 * Returns 0 pass, 1 fail, 2 inconclusive (REF itself faulted: only allowed
 * in the poisoned pass). */
static int run_one(const MipsCpu *entry, const PPArg *args, uint32_t below_sp, const char *what, int poisoned)
{
    memcpy(g_snap, mipsi_mem, MIPSI_MEM_SIZE);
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
    if (!poisoned) memset(g_wmap, 0, MIPSI_MEM_SIZE);
    mipsi_wmap = poisoned ? NULL : g_wmap;
    int rr = mipsi_call(&r, g_info->addr, 200000000);
    mipsi_wmap = NULL;
    memcpy(g_ref, mipsi_mem, MIPSI_MEM_SIZE);
    /* compared: all 8 MB of RDRAM, plus the caller's stack frames in the
     * scratch area (at/above the caller's sp): outputs written through
     * pointers to caller locals must match too. Excluded: the callee's own
     * frame and everything below it (REF frame / CAND shadow frames). */
    uint32_t cmp_hi = MIPSI_RAM_SIZE, stk_lo = (below_sp & 0x1FFFFFFFu);
    if (stk_lo < MIPSI_MEM_SIZE && stk_lo >= MIPSI_RAM_SIZE) cmp_hi = MIPSI_MEM_SIZE;
    g_cmp_hi = cmp_hi; g_stk_lo = stk_lo;
    long changed = 0;
    for (uint32_t i = 0; i < cmp_hi; i++) {
        if (i == MIPSI_RAM_SIZE) i = stk_lo;
        changed += g_ref[i] != g_snap[i];
    }
    if (poisoned && rr != 0) {          /* poisoned state crashed the ROM: no verdict */
        memcpy(mipsi_mem, g_snap, MIPSI_MEM_SIZE);
        return 2;
    }
    /* CAND */
    memcpy(mipsi_mem, g_snap, MIPSI_MEM_SIZE);
    pp_sp = sp;
    jmp_buf jb;
    PPRet cr;
    memset(&cr, 0, sizeof cr);
    int cfault = 0;
    pp_fault_jmp = &jb;
    if (setjmp(jb) == 0) cr = g_info->fn(args);
    else cfault = 1;
    pp_fault_jmp = NULL;
    /* compare */
    long ndiff = 0; uint32_t first = 0;
    for (uint32_t i = 0; i < cmp_hi; i++) {
        if (i == MIPSI_RAM_SIZE) i = stk_lo;
        if (mipsi_mem[i] != g_ref[i]) { if (!ndiff) first = i; ndiff++; }
    }
    int retok = 1;
    if (g_info->ret == 'i') {
        uint32_t m = g_info->rbits == 32 ? 0xFFFFFFFFu : ((1u << g_info->rbits) - 1);
        retok = (((uint32_t)r.r[2] ^ cr.i) & m) == 0;
    } else if (g_info->ret == 'f') { uint32_t v; memcpy(&v, &cr.f, 4); retok = r.f[0] == v; }
    else if (g_info->ret == 'd') { uint64_t u = (uint64_t)r.f[1] << 32 | r.f[0], v; memcpy(&v, &cr.d, 8); retok = u == v; }
    int ok = rr == 0 && !cfault && ndiff == 0 && retok;
    if (poisoned && !ok && (r.mmio_writes > 0 || (cfault && strstr(pp_fault_msg, "bad address")))) {
        /* the poisoned state made REF store through a wild pointer (mipsi
         * drops it as MMIO; hardware would take an address error) and/or
         * the port trapped on it: no verdict */
        memcpy(mipsi_mem, g_snap, MIPSI_MEM_SIZE);
        return 2;
    }
    if (!poisoned) g_changed_total += changed;
    if (g_verbose) {
        printf("    %sargs:", poisoned ? "[poisoned] " : "");
        for (int i = 0; g_info->sig[i]; i++)
            if (args[i].k == 'f') printf(" %g", args[i].v.f); else printf(" 0x%08X", args[i].v.i);
        printf("  ret v0=0x%08X f0=%08X\n", (uint32_t)r.r[2], r.f[0]);
        long shown = 0;
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE && shown < 12; i += 4)
            if (memcmp(g_ref + i, g_snap + i, 4)) {
                printf("      0x%08X: %08X -> %08X\n", 0x80000000u + i,
                       (unsigned)(g_snap[i] << 24 | g_snap[i+1] << 16 | g_snap[i+2] << 8 | g_snap[i+3]),
                       (unsigned)(g_ref[i] << 24 | g_ref[i+1] << 16 | g_ref[i+2] << 8 | g_ref[i+3]));
                shown++;
            }
    }
    if (!ok || g_verbose)
        printf("  %s %s%s: REF %s (%llu instr, %ld bytes changed)%s%s; diff %ld bytes%s%06X; ret %s\n",
               ok ? "PASS" : "FAIL", what, poisoned ? " [write-set poisoned]" : "", rr == 0 ? "ok" : r.fault_msg,
               (unsigned long long)r.icount, changed,
               cfault ? "; CAND fault: " : "", cfault ? pp_fault_msg : "",
               ndiff, ndiff ? " first @0x80" : "", ndiff ? first : 0, retok ? "same" : "DIFFERENT");
    memcpy(mipsi_mem, g_snap, MIPSI_MEM_SIZE);
    return ok ? 0 : 1;
}

/* One differential = the natural run, then (if REF wrote anything that is
 * compared) a second run from the same state with every byte REF wrote
 * XOR-poisoned. Dump states are often idempotent (the frame already wrote
 * these outputs, so a wrong-but-same-value write is invisible); poisoning the
 * write set makes every output observable. */
static void differential(const MipsCpu *entry, const PPArg *args, uint32_t below_sp)
{
    char what[160];
    snprintf(what, sizeof what, "%s #%d", g_case, g_hits);
    memcpy(g_orig, mipsi_mem, MIPSI_MEM_SIZE);
    int r1 = run_one(entry, args, below_sp, what, 0);
    int r2 = 2;
    long nw = 0;
    for (uint32_t i = 0; i < g_cmp_hi; i++) {
        if (i == MIPSI_RAM_SIZE) i = g_stk_lo;
        if (g_wmap[i]) { mipsi_mem[i] ^= 0xA5; nw++; }
    }
    if (nw) {
        r2 = run_one(entry, args, below_sp, what, 1);
        g_poison_runs++;
        if (r2 == 2) g_poison_inconclusive++;
    }
    memcpy(mipsi_mem, g_orig, MIPSI_MEM_SIZE);
    if (r1 == 0 && r2 != 1) g_pass++; else g_fail++;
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

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: oracle CASEFILE [-v]   (reads ipa_maps.txt next to CASEFILE)\n"); return 2; }
    g_verbose = argc > 2 && !strcmp(argv[2], "-v");
    g_snap = malloc(MIPSI_MEM_SIZE);
    g_ref = malloc(MIPSI_MEM_SIZE);
    g_orig = malloc(MIPSI_MEM_SIZE);
    g_wmap = calloc(1, MIPSI_MEM_SIZE);
    mipsi_mem = malloc(MIPSI_MEM_SIZE);
    pp_mem = mipsi_mem;
    /* IPA maps for ROM callees: lines "ADDRHEX map" (gen/ipa_maps.txt) */
    {
        char ip[1100]; snprintf(ip, sizeof ip, "%s", argv[1]);
        char *sl = strrchr(ip, '/'); if (sl) strcpy(sl + 1, "ipa_maps.txt"); else strcpy(ip, "ipa_maps.txt");
        FILE *im = fopen(ip, "r");
        unsigned a; char m[200];
        while (im && fscanf(im, "%x %199s", &a, m) == 2) pp_set_ipa_map(a, m);
        if (im) fclose(im);
    }
    FILE *cf = fopen(argv[1], "r");
    if (!cf) return 2;
    char line[1024];
    int total_fail = 0, total_pass = 0, cases = 0, skipped = 0;
    while (fgets(line, sizeof line, cf)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char mode[16], name[128], dump[512];
        int off = 0;
        if (sscanf(line, "%15s %127s %511s %n", mode, name, dump, &off) < 3) continue;
        g_info = lookup(name);
        if (!g_info) { printf("CASE %s: no port registered\n", name); total_fail++; continue; }
        uint8_t *d = load_dump(dump);
        if (!d) { printf("SKIP %s: dump %s missing\n", name, dump); skipped++; continue; }
        static char cname[700];
        const char *base = strrchr(dump, '/') ? strrchr(dump, '/') + 1 : dump;
        g_pass = g_fail = g_hits = 0; g_changed_total = 0;
        memcpy(mipsi_mem, d, MIPSI_MEM_SIZE);
        memset(mipsi_mem + MIPSI_RAM_SIZE, 0, MIPSI_MEM_SIZE - MIPSI_RAM_SIZE);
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
        } else {
            PPArg a[16];
            char *p = line + off;
            int n = 0;
            for (char *tok = strtok(p, " \t\n"); tok && n < 16; tok = strtok(NULL, " \t\n"), n++) {
                if (!strncmp(tok, "f:", 2)) { a[n].k = 'f'; a[n].v.f = strtof(tok + 2, 0); }
                else if (!strncmp(tok, "d:", 2)) { a[n].k = 'd'; a[n].v.d = strtod(tok + 2, 0); }
                else if (!strncmp(tok, "*", 1)) { a[n].k = 'i'; a[n].v.i = pp_ld_u32((uint32_t)strtoul(tok + 1, 0, 0)); }
                else { a[n].k = 'i'; a[n].v.i = (uint32_t)strtoll(tok, 0, 0); }
            }
            snprintf(cname, sizeof cname, "%s(direct)@%s", name, base);
            g_case = cname; g_hits = 1;
            differential(NULL, a, MIPSI_STACK_TOP);
        }
        cases++;
        printf("CASE %-58s %s  %d/%d differentials pass, REF changed %ld bytes total\n", g_case,
               (g_fail == 0 && g_pass > 0) ? "PASS" : (g_pass + g_fail == 0 ? "NOHIT" : "FAIL"),
               g_pass, g_pass + g_fail, g_changed_total);
        total_pass += g_pass; total_fail += g_fail;
    }
    printf("TOTAL %d cases, %d differentials pass, %d fail, %d skipped; write-set-poisoned reruns %ld (%ld inconclusive: wild pointer from the poisoned state)\n",
           cases, total_pass, total_fail, skipped, g_poison_runs, g_poison_inconclusive);
    return total_fail ? 1 : 0;
}
