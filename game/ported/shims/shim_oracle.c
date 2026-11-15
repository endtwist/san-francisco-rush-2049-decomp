/* gamecore/ported/shims/shim_oracle.c — ROM-vs-shim differential oracle for
 * every shim that has a ROM counterpart (docs/060). Validation build only
 * (links mipsi; never part of libgamecore_ported.a).
 *
 * One differential (same model as rt/oracle.c, docs/058):
 *   REF  = the ROM routine at the shim's address, run in mipsi from the state;
 *   CAND = the shim, natively on the same memory (gc_rdram == mipsi_mem);
 *   PASS iff all 8 MB of RDRAM are byte-identical afterwards, the return value
 *   is identical (v0 masked to the return width, or f0 bits) and neither side
 *   faulted. Stacks / shadow frames live in the scratch area above 8 MB
 *   (not compared). A REF fault (state the ROM cannot run in mipsi, e.g. a
 *   blocking receive that would context-switch) is INVALID, not evidence.
 *   Every differential is run twice: ISOLATED (callees of the shim outside
 *   its own source file run as ROM code in mipsi, so a diff is attributable
 *   to the shim alone) and NATIVE (callees run as their shims: the chain).
 *   Both must pass.
 *
 * Contexts:
 *   capture  every distinct (parent, dump) of gamecore/ported/test/cases.txt
 *            is run in mipsi with a hook on every shim address; each real
 *            call (real args, real memory) is a differential (cap per shim
 *            per dump and per shim overall);
 *   direct   synthetic suites (deterministic PRNG) on a real dump: edge
 *            alignments/lengths, every printf conversion the ROM formatter
 *            implements, float sweeps incl. NaN/Inf/denormal/huge, synthetic
 *            queues/threads/scheduler records in free RAM.
 * Plus: every PPS_* data address in pp_shims.h is re-derived from the ROM's
 * own lui/addiu|lw|sw pairs in the dump's code and must match.
 *
 * usage: shim_oracle CASES.txt [-v] [-f NAME[,NAME]] [-m MAXDUMPS]
 * env:   ROOT (repo root), M64CTL (default /tmp/m64ctl; missing -> fixtures only)
 * exit:  0 iff no shim FAILs (UNTESTED is reported, not fatal). */
#include "mipsi.h"
#include "pp_shims.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <zlib.h>

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];
PPRet pp_rom_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);

#define SX(v) ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))
static uint8_t *g_snap, *g_ref, *g_cand;
static int g_native, g_verbose, g_nested;
static const char *g_filter;

/* the oracle's fallback: NATIVE -> shims, ISOLATED -> ROM in mipsi */
static long g_rom_fallbacks;   /* NATIVE-mode calls that had neither port nor shim */
PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    if (g_native) {
        const PPShim *s = pp_shim_lookup(addr);
        if (s) return pp_shim_invoke(s, n, sig, args);
        g_rom_fallbacks++;
    }
    return pp_rom_unported_call(addr, sig, label, n, args);
}

/* ---- per-shim stats ------------------------------------------------------ */
typedef struct { int cap_pass, dir_pass, fail, invalid, wrote; char first_fail[300]; } Stat;
static Stat g_st[128];
static int sidx(const PPShim *s) { return (int)(s - pp_shim_table); }
static int in_filter(const char *name)
{
    if (!g_filter) return 1;
    size_t n = strlen(name);
    for (const char *p = g_filter; (p = strstr(p, name)); p += n)
        if ((p == g_filter || p[-1] == ',') && (p[n] == 0 || p[n] == ',')) return 1;
    return 0;
}

/* shims with a ROM routine to compare against (class 'h' ones are checked
 * separately for RDRAM neutrality where mipsi can run them) */
static int validatable(const PPShim *s) { return s->klass == 'a' || s->klass == 'b'; }

/* return class / bits */
static char ret_of(const PPShim *s) { return s->vfn ? 'i' : s->info->ret; }
static int rbits_of(const PPShim *s) { return s->vfn ? 32 : s->info->rbits; }
static const char *sig_of(const PPShim *s) { return s->vfn ? "iiiiiiii" : s->info->sig; }

/* ---- dumps ---------------------------------------------------------------- */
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
    if (!(m[0x400] == 0x3C && m[0x401] == 0x08)) gc_deswap_words(m, GC_RDRAM_SIZE);
    free(cache);
    cache = m;
    snprintf(last, sizeof last, "%s", path);
    return m;
}

/* ---- o32 argument marshalling (as rt/oracle.c) ---------------------------- */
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
        int nw = (k == 'd' || k == 'l') ? 2 : 1;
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

/* ---- one differential ----------------------------------------------------- */
/* compare window: whole RDRAM, or (PI DMA, class 'b') only [lo, hi) */
static u32 g_cmp_lo, g_cmp_hi;

static int run_cand(const PPShim *s, int n, const char *sig, const PPArg *args, uint32_t sp,
                    const MipsCpu *r, int native, char *why, size_t whylen)
{
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp = sp;
    g_native = native;
    jmp_buf jb;
    PPRet cr;
    memset(&cr, 0, sizeof cr);
    int cfault = 0;
    pp_fault_jmp = &jb;
    if (setjmp(jb) == 0) cr = pp_shim_invoke(s, n, sig, args);
    else cfault = 1;
    pp_fault_jmp = NULL;
    g_native = 0;
    long ndiff = 0; uint32_t first = 0;
    if (memcmp(mipsi_mem + g_cmp_lo, g_ref + g_cmp_lo, g_cmp_hi - g_cmp_lo))
        for (uint32_t i = g_cmp_lo; i < g_cmp_hi; i++)
            if (mipsi_mem[i] != g_ref[i]) { if (!ndiff) first = i; ndiff++; }
    int retok = 1;
    char rc = ret_of(s);
    if (rc == 'i') {
        int b = rbits_of(s);
        uint32_t m = b == 32 ? 0xFFFFFFFFu : ((1u << b) - 1);
        retok = (((uint32_t)r->r[2] ^ cr.i) & m) == 0;
    } else if (rc == 'f') { uint32_t v; memcpy(&v, &cr.f, 4); retok = r->f[0] == v; }
    else if (rc == 'd') { uint64_t u = (uint64_t)r->f[1] << 32 | r->f[0], v; memcpy(&v, &cr.d, 8); retok = u == v; }
    if (cfault || ndiff || !retok)
        snprintf(why, whylen, "%s: %s%sdiff %ld B%s%06X ret %s (ref v0=%08X f0=%08X cand i=%08X)",
                 native ? "native" : "isolated", cfault ? pp_fault_msg : "", cfault ? "; " : "", ndiff,
                 ndiff ? " first @0x80" : "", ndiff ? first : 0, retok ? "same" : "DIFFERENT",
                 (uint32_t)r->r[2], r->f[0], cr.i);
    return !cfault && ndiff == 0 && retok;
}

/* returns 1 pass, 0 fail, -1 invalid */
static int differential(const PPShim *s, const MipsCpu *entry, int n, const char *sig, const PPArg *args,
                        uint32_t below_sp, const char *ctx, int is_capture)
{
    Stat *st = &g_st[sidx(s)];
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    uint32_t sp = (below_sp - 0x800) & ~7u;
    MipsCpu r;
    if (entry) r = *entry; else mipsi_init(&r);
    r.r[29] = SX(sp);
    r.icount = 0;
    if (entry) {
        for (int i = 4; i < 16; i++) pp_st_u32(sp + 4 * i, pp_ld_u32((uint32_t)entry->r[29] + 4 * i));
    } else cpu_from_args(&r, sig, args);
    /* the CAND runs restore from g_snap: keep the replicated stack args there */
    memcpy(g_snap + GC_RDRAM_SIZE, mipsi_mem + GC_RDRAM_SIZE, PP_SCRATCH_SIZE);
    g_nested = 1;
    int rr = mipsi_call(&r, s->addr, 200000000);
    memcpy(g_ref, mipsi_mem, GC_RDRAM_SIZE);
    if (rr != 0) {
        st->invalid++;
        if (g_verbose) printf("  INVALID %s %s: REF fault %s\n", s->name, ctx, r.fault_msg);
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        g_nested = 0;
        return -1;
    }
    int wrote = memcmp(g_ref + g_cmp_lo, g_snap + g_cmp_lo, g_cmp_hi - g_cmp_lo) != 0;
    char why1[300] = "", why2[300] = "";
    int ok1 = run_cand(s, n, sig, args, sp, &r, 0, why1, sizeof why1);
    int ok2 = run_cand(s, n, sig, args, sp, &r, 1, why2, sizeof why2);
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    g_nested = 0;
    if (ok1 && ok2) {
        if (is_capture) st->cap_pass++; else st->dir_pass++;
        st->wrote += wrote;
        if (g_verbose > 1) printf("  PASS %s %s\n", s->name, ctx);
        return 1;
    }
    st->fail++;
    if (!st->first_fail[0]) snprintf(st->first_fail, sizeof st->first_fail, "%s: %s", ctx, ok1 ? why2 : why1);
    printf("  FAIL %s %s: %s\n", s->name, ctx, ok1 ? why2 : why1);
    return 0;
}

/* ---- capture -------------------------------------------------------------- */
static int g_cap_dump[128], g_cap_total[128];
#define CAP_PER_DUMP 4
#define CAP_TOTAL    48
static const char *g_ctx;

static int capture_hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)u;
    if (g_nested) return 0;
    const PPShim *s = pp_shim_lookup(addr);
    if (!s) return 0;
    int i = sidx(s);
    if (g_cap_dump[i] >= CAP_PER_DUMP || g_cap_total[i] >= CAP_TOTAL) return 0;
    PPArg a[16];
    const char *sig = sig_of(s);
    args_from_cpu(c, sig, a);
    g_cmp_lo = 0; g_cmp_hi = GC_RDRAM_SIZE;
    if (s->addr == 0x80008630u) return 0;   /* PI DMA: direct suite only (see below) */
    int v = differential(s, c, (int)strlen(sig), sig, a, (uint32_t)c->r[29], g_ctx, 1);
    if (v >= 0) { g_cap_dump[i]++; g_cap_total[i]++; }
    return 0;
}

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

typedef struct { char dump[600]; unsigned parent; } Pair;
static int cmp_pair(const void *a, const void *b)
{
    const Pair *x = a, *y = b;
    int c = strcmp(x->dump, y->dump);
    return c ? c : (x->parent > y->parent) - (x->parent < y->parent);
}

static void run_captures(const char *casefile, int maxdumps)
{
    FILE *f = fopen(casefile, "r");
    if (!f) { printf("SKIP capture: cannot open %s\n", casefile); return; }
    int cap = 4096, np = 0;
    Pair *p = malloc(sizeof(Pair) * cap);
    char raw[1400], line[2048];
    while (fgets(raw, sizeof raw, f)) {
        if (strncmp(raw, "capture ", 8)) continue;
        expand(raw, line, sizeof line);
        char name[128], dump[600]; unsigned parent;
        if (sscanf(line, "capture %127s %599s %x", name, dump, &parent) != 3) continue;
        if (np == cap) { cap *= 2; p = realloc(p, sizeof(Pair) * cap); }
        snprintf(p[np].dump, sizeof p[np].dump, "%s", dump); p[np].parent = parent; np++;
    }
    fclose(f);
    qsort(p, (size_t)np, sizeof(Pair), cmp_pair);
    mipsi_clear_hooks();
    for (int i = 0; i < pp_shim_count; i++)
        if (validatable(&pp_shim_table[i]) && in_filter(pp_shim_table[i].name))
            mipsi_set_hook(pp_shim_table[i].addr, capture_hook, NULL);
    int ndumps = 0, nrun = 0, nmissing = 0;
    const char *cur = "";
    uint8_t *d = NULL;
    for (int k = 0; k < np; k++) {
        if (k && !strcmp(p[k].dump, p[k - 1].dump) && p[k].parent == p[k - 1].parent) continue;
        if (strcmp(cur, p[k].dump)) {
            cur = p[k].dump;
            d = load_dump(cur);
            if (!d) { nmissing++; continue; }
            if (maxdumps && ndumps >= maxdumps) break;
            ndumps++;
            memset(g_cap_dump, 0, sizeof g_cap_dump);
        }
        if (!d) continue;
        memcpy(mipsi_mem, d, GC_RDRAM_SIZE);
        memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
        static char ctx[700];
        const char *base = strrchr(cur, '/') ? strrchr(cur, '/') + 1 : cur;
        snprintf(ctx, sizeof ctx, "capture<-%08X@%s", p[k].parent, base);
        g_ctx = ctx;
        MipsCpu c;
        mipsi_init(&c);
        mipsi_call(&c, p[k].parent, 30000000);
        nrun++;
    }
    mipsi_clear_hooks();
    printf("capture: %d parent runs over %d dumps (%d dump files missing -> skipped)\n", nrun, ndumps, nmissing);
    free(p);
}

/* ---- direct suites ------------------------------------------------------- */
static uint64_t g_rng = 0x9E3779B97F4A7C15ull;
static u32 rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return (u32)(g_rng >> 16); }
static f32 rndf(f32 lo, f32 hi) { return lo + (hi - lo) * (f32)(rnd() & 0xFFFFFF) / (f32)0x1000000; }
static f32 bitsf(u32 u) { f32 f; memcpy(&f, &u, 4); return f; }

static int ret0_hook(MipsCpu *c, uint32_t addr, void *u) { (void)addr; (void)u; c->r[2] = 0; return 1; }

#define SCR 0x807E0000u     /* synthetic data area (both sides start identical) */
static int g_ndirect;

static void D(const char *name, const char *ctx, int n, const char *sig, const PPArg *a)
{
    const PPShim *s = pp_shim_lookup_name(name);
    if (!s || !in_filter(name)) return;
    g_cmp_lo = 0; g_cmp_hi = GC_RDRAM_SIZE;
    differential(s, NULL, n, sig, a, PP_STACK_TOP, ctx, 0);
    g_ndirect++;
}
#define AI(x) pp_ai((u32)(x))
#define AF(x) pp_af((f32)(x))
#define AD(x) pp_ad((f64)(x))

static void fill_rand(u32 a, u32 n) { for (u32 i = 0; i < n; i++) pp_st_u8(a + i, (u8)rnd()); }

static void suite_mem(void)
{
    char ctx[96];
    for (int t = 0; t < 120; t++) {
        u32 dst = SCR + (rnd() & 0x3F), src = SCR + 0x4000 + (rnd() & 0x3F);
        u32 n = (t < 40) ? (u32)t : (rnd() % 600);
        int c = (t & 3) == 0 ? 0 : (int)(rnd() & 0x1FF);
        fill_rand(SCR, 0x8000);
        snprintf(ctx, sizeof ctx, "direct#%d(dst&3=%u,n=%u)", t, dst & 3, n);
        PPArg a[3] = { AI(dst), AI((u32)c), AI(n) };
        D("memset", ctx, 3, "iii", a);
        PPArg b[3] = { AI(dst), AI(src), AI(n) };
        D("memcpy", ctx, 3, "iii", b);
        PPArg z[2] = { AI(dst), AI(t < 110 ? n : (u32)-(s32)(rnd() & 0xF)) };
        D("bzero", ctx, 2, "ii", z);
        pp_st_u8(src + n, 0);
        PPArg l[1] = { AI(src) };
        D("strlen", ctx, 1, "i", l);
        PPArg m[3] = { AI(src), AI(pp_ld_u8(src + (n ? rnd() % n : 0)) | (t & 1 ? 0x100 : 0)), AI((s32)n - (t % 5 == 0)) };
        D("memchr", ctx, 3, "iii", m);
    }
    /* bcopy / bcmp (batch 14, docs/105): every length 0..40 then random ones, every alignment pair, the copy
     * direction cases (dst below src, dst inside [src, src + n), dst at / past the end, dst == src) with
     * overlapping and disjoint ranges; bcmp on equal ranges with one byte changed at every position class */
    for (int t = 0; t < 400; t++) {
        u32 n = t < 41 ? (u32)t : (rnd() % 700);
        u32 src = SCR + 0x2000 + (rnd() & 0x3F), dst;
        switch (t % 6) {
        case 0: dst = SCR + 0x5000 + (rnd() & 0x3F); break;                 /* disjoint, above */
        case 1: dst = src - (rnd() % (n + 8)) - 1; break;                   /* below, overlapping when close */
        case 2: dst = src + 1 + (n ? rnd() % n : 0); break;                 /* inside: backward copy */
        case 3: dst = src + n; break;                                       /* just past the end: forward */
        case 4: dst = src; break;
        default: dst = src + ((rnd() & 3) << 2) - 8; break;                  /* same alignment, near */
        }
        fill_rand(SCR, 0x8000);
        snprintf(ctx, sizeof ctx, "direct#%d(case %d,src&3=%u,dst&3=%u,n=%u)", t, t % 6, src & 3, dst & 3, n);
        PPArg b[3] = { AI(src), AI(dst), AI(n) };
        D("bcopy", ctx, 3, "iii", b);
        u32 a2 = SCR + 0x6000 + (rnd() & 0x3F);
        for (u32 i = 0; i < n; i++) pp_st_u8(a2 + i, pp_ld_u8(src + i));
        if (t % 3 && n) pp_st_u8(a2 + (t % 7 == 0 ? 0 : t % 7 == 1 ? n - 1 : rnd() % n), (u8)(pp_ld_u8(src) ^ (1u << (t & 7))) );
        PPArg c[3] = { AI(src), AI(a2), AI(t % 37 == 5 ? (u32)-(s32)(rnd() & 0xF) : n) };
        D("bcmp", ctx, 3, "iii", c);
    }
}

static void put_str(u32 a, const char *s) { size_t n = strlen(s) + 1; for (size_t i = 0; i < n; i++) pp_st_u8(a + (u32)i, (u8)s[i]); }

static void suite_printf(void)
{
    static const char *fmts[] = {
        "PLAYER %d", "%s%s", "%d:%02d.%03d", "%01d:%02d.%03d", "%0*d", "%s\n%d %s", "CONTROLLER %d %s",
        "%d/8", "C%dPALETTE", "%5d|%-5d|%05d|%+d|% d", "%x %X %#x %#o %o %u", "%c%c%c", "%%", "%10s|%-10s|%.2s",
        "%ld %lu %lx %hd %hu", "%i", "%p", "%*d|%-*d", "%.*s", "%.0d|%.3d|%.5x", "%f", "%.2f", "%10.4f", "%e",
        "%E", "%g", "%G", "%.3g", "%#g", "%+.1e", "%-12.3f|", "%012.5f", "%.0f", "%#.0f", "%a%k%y", "%", "x%5", "%hhd",
        "%q", "%n", "abc%n|%d", "%d|%f", "%s %e|%d %g", "%c%.3f%c", "%x%#.2e", "%.45f", "%.50e|%.41g", "%60.44f",
    };
    char ctx[160];
    for (int t = 0; t < (int)(sizeof fmts / sizeof fmts[0]); t++) {
        for (int rep = 0; rep < 12; rep++) {
            u32 buf = SCR, fmt = SCR + 0x1000, s1 = SCR + 0x1100, s2 = SCR + 0x1180, nptr = SCR + 0x1200;
            fill_rand(SCR, 0x400);
            put_str(fmt, fmts[t]);
            put_str(s1, rep & 1 ? "LONGER STRING VALUE" : "AB");
            put_str(s2, "xyz");
            PPArg a[16]; char sig[17];
            int n = 0;
            a[n++] = AI(buf); a[n++] = AI(fmt);
            const char *f = fmts[t];
            /* one argument of the right o32 class per conversion (and per '*') */
            static const s32 iv[] = { 0, 1, -1, 2147483647, (s32)0x80000000, 12345, -54321, 65535 };
            static const u64 sp[] = { 0x7FF0000000000000ull, 0xFFF0000000000000ull, 0x7FF8000000000000ull,
                                      0x0000000000000001ull, 0x8000000000000000ull, 0x4415AF1D78B58C40ull };
            int conv = 0;
            for (const char *q = f; *q && n < 14; q++) {
                if (*q != '%') continue;
                q++;
                while (*q && strchr("-+ #0123456789.*hlL", *q)) {
                    if (*q == '*') a[n++] = AI((s32)(rnd() % 41) - 20);
                    q++;
                }
                if (!*q) break;
                char c = *q;
                if (c == 's') a[n++] = AI(conv & 1 ? s2 : s1);
                else if (c == 'n') a[n++] = AI(nptr);
                else if (strchr("feEgG", c)) {
                    f64 v;
                    if (rep < 6 && conv == 0) { u64 u = sp[rep]; memcpy(&v, &u, 8); }
                    else v = (f64)(s32)rnd() / (f64)((rnd() & 0xFFF) + 1) * ((rep & 1) ? 1e-3 : 1e5);
                    a[n++] = AD(v);
                } else if (c != '%')
                    a[n++] = AI(rep < 8 && conv == 0 ? (u32)iv[rep] : (rep & 1 ? rnd() : (u32)((s32)rnd() % 100000)));
                conv++;
            }
            while (n < 6) a[n++] = AI(rnd());   /* surplus args are legal and must be ignored */
            for (int k = 0; k < n; k++) sig[k] = a[k].k;
            sig[n] = 0;
            snprintf(ctx, sizeof ctx, "direct(\"%s\" #%d)", f, rep);
            D("sprintf", ctx, n, sig, a);
            /* fcvt(buf, fmt, ap) directly with ap in RDRAM (the two direct ROM callers' shape) */
            u32 ap = SCR + 0x2000;
            int slot = 0;
            for (int k = 2; k < n; k++) {
                if (a[k].k == 'd') { u64 u; memcpy(&u, &a[k].v.d, 8); slot = (slot + 1) & ~1;
                    pp_st_u32(ap + 4 * slot, (u32)(u >> 32)); pp_st_u32(ap + 4 * slot + 4, (u32)u); slot += 2; }
                else pp_st_u32(ap + 4 * slot++, a[k].v.i);
            }
            PPArg fc[3] = { AI(buf), AI(fmt), AI(ap) };
            D("fcvt", ctx, 3, "iii", fc);
        }
    }
}

static void suite_math(void)
{
    char ctx[96];
    static const u32 special[] = { 0, 0x80000000u, 0x7F800000u, 0xFF800000u, 0x7FC00000u, 0x00000001u, 0x007FFFFFu,
                                   0x4B000000u, 0xCB000000u, 0x4AFFFFFFu, 0x3F800000u, 0xBF800000u, 0x3F000000u,
                                   0x4E800000u, 0x4E7FFFFFu, 0x40490FDBu, 0x3FC90FDBu, 0x7F7FFFFFu };
    for (int t = 0; t < 400; t++) {
        f32 x;
        if (t < (int)(sizeof special / 4)) x = bitsf(special[t]);
        else if (t < 200) x = rndf(-10.f, 10.f);
        else if (t < 300) x = rndf(-1e6f, 1e6f);
        else x = bitsf(rnd());
        snprintf(ctx, sizeof ctx, "direct(x=0x%08X)", gc_bits_from_f32(x));
        PPArg a[1] = { AF(x) };
        D("sinf", ctx, 1, "f", a);
        D("cosf", ctx, 1, "f", a);
        D("sqrtf", ctx, 1, "f", a);
        PPArg m[2] = { AF(x), AI(SCR + 0x40) };
        D("modff", ctx, 2, "fi", m);
        f64 dv; u64 u = ((u64)rnd() << 32) | rnd();
        if (t < 8) { static const u64 ds[] = { 0x7FF0000000000000ull, 0xFFF0000000000000ull, 0x7FF8000000000001ull,
                     0x7FF0000000000001ull, 0, 0x8000000000000000ull, 0x3FF0000000000000ull, 0xFFFFFFFFFFFFFFFFull };
                     u = ds[t]; }
        memcpy(&dv, &u, 8);
        PPArg d[1] = { AD(dv) };
        D("__isinf", ctx, 1, "d", d);
        D("__isnan", ctx, 1, "d", d);
    }
}


/* modf / __ecvt_internal / __round_helper (batch 15 lane G): fcvt's same-TU libm helpers, registered at their own
 * ROM addresses. Edge doubles: +-0, +-inf, NaNs, denormals, 2^52 / 2^53 boundaries, exact integers, huge, tiny,
 * 9.999.. rounding carries, one value per binary exponent class (biased 0..2047, both signs), then random bits. */
static f64 bitsd(u64 u) { f64 d; memcpy(&d, &u, 8); return d; }
static const u64 g_dedge[] = {
    0, 0x8000000000000000ull, 0x7FF0000000000000ull, 0xFFF0000000000000ull, 0x7FF8000000000000ull,
    0xFFF8000000000001ull, 0x7FF0000000000001ull, 0x0000000000000001ull, 0x800FFFFFFFFFFFFFull, 0x0010000000000000ull,
    0x4330000000000000ull /* 2^52 */, 0x432FFFFFFFFFFFFFull, 0x4330000000000001ull, 0xC330000000000000ull,
    0xC32FFFFFFFFFFFFFull, 0x4340000000000000ull /* 2^53 */, 0x7FEFFFFFFFFFFFFFull, 0xFFEFFFFFFFFFFFFFull,
    0x3FF0000000000000ull, 0xBFF0000000000000ull, 0x3FE0000000000000ull, 0xBFE0000000000000ull,
    0x3FEFFFFFFFFFFFFFull, 0xBFEFFFFFFFFFFFFFull, 0x3FF8000000000000ull, 0xBFF8000000000000ull,
    0x4023FFFFFFFFFFFFull /* 9.999.. */, 0xC023FFFFFFFFFFFFull, 0x4058FFFFFFFFFFFFull, 0x40FE23FFFFFFFFFFull,
    0x4415AF1D78B58C40ull /* 1e20 */, 0x3C9CD2B297D889BCull /* 1e-16 */, 0x01A56E1FC2F8F359ull /* 1e-300 */,
    0x7E37E43C8800759Cull /* 1e300 */, 0x3FB999999999999Aull /* 0.1 */, 0x3FEFAE147AE147AEull /* 0.99 */,
    0x405EDD2F1A9FBE77ull /* 123.456 */, 0xC0FE23F333333333ull, 0x4076400000000000ull /* 356 */,
    0x3FEFFFFFFFFFFFFEull, 0x400FFFFFFFFFFFFFull, 0x40C387FFFFFFFFFFull,
};
#define NDEDGE ((int)(sizeof g_dedge / sizeof g_dedge[0]))

static f64 dsample(int t)
{
    if (t < NDEDGE) return bitsd(g_dedge[t]);
    t -= NDEDGE;
    if (t < 4096) {                     /* every exponent class (biased 0..2047 incl. denormal/inf/NaN), both signs */
        u64 e = (u64)(t >> 1) & 0x7FF;
        return bitsd(((u64)(t & 1) << 63) | (e << 52) | ((((u64)rnd() << 32) | rnd()) & 0xFFFFFFFFFFFFFull));
    }
    if (t < 4600) { s32 k = (s32)rnd() % 2000000; return (f64)k / (f64)((t & 3) == 0 ? 1 : (t & 3) == 1 ? 8 : 1000); }
    return bitsd(((u64)rnd() << 32) | rnd());
}

static void suite_libm_fcvt(void)
{
    char ctx[200];
    /* modf(x, &ip): every sample class */
    for (int t = 0; t < 5000; t++) {
        f64 x = dsample(t);
        u64 xb; memcpy(&xb, &x, 8);
        snprintf(ctx, sizeof ctx, "direct(modf x=0x%016llX)", (unsigned long long)xb);
        PPArg m[2] = { AD(x), AI(SCR + 0x40 + 8 * (t & 3)) };
        D("modf", ctx, 2, "di", m);
    }
    /* __ecvt_internal(number, prec, flags, signp, fmtch, startp, endp): fcvt's call shape (endp = startp + 348)
     * on the edge values and exponent classes, f/e/E/g/G, prec 0..60, ALT flag (8) on/off plus other bits */
    static const char fm[] = "feEgG";
    for (int t = 0; t < 4800; t++) {
        f64 x = dsample(t);
        u64 xb; memcpy(&xb, &x, 8);
        u32 ex = (u32)(xb >> 52) & 0x7FF;
        char ch = fm[t % 5];
        if (ex == 0x7FF) continue;                      /* fcvt prints inf/NaN itself (never calls ecvt on them) */
        if (ex > 0x3FF + 1000) continue;                /* > 2^1000: >300 integer digits, past fcvt's 348-byte buffer */
        s32 prec = t < 1200 ? t % 61 : (s32)(rnd() % 45);
        if (ch == 'f' && ex > 0x3FF + 900 && prec > 20) prec = 20;
        s32 flags = (t & 8) ? 8 : 0;
        if (t % 7 == 3) flags |= (s32)(rnd() & 0x1F7);
        u32 buf = SCR + 0x1000, signp = SCR + 0x100;
        fill_rand(SCR, 0x2000);
        snprintf(ctx, sizeof ctx, "direct(__ecvt_internal x=0x%016llX prec=%d flags=0x%X '%c')", (unsigned long long)xb, prec, flags, ch);
        PPArg e[7] = { AD(x), AI(prec), AI(flags), AI(signp), AI((u32)ch), AI(buf), AI(buf + 348) };
        D("__ecvt_internal", ctx, 7, "diiiiii", e);
    }
    /* __round_helper(value, exponent, start, end, nextDigit, sign): digit strings with/without '.', all-9 carries
     * into a new leading digit (exponent NULL: writes before start) or into *exponent; value 0 (uses nextDigit),
     * below / at / above the 0.5 threshold; sign '-' (trailing-zero strip) / 0 / '+' */
    static const char *digs[] = { "9", "99.99", "9.999", "1234.5", "0.000", "0.0", "1999", "5", "0.05",
                                  "8.9999999", "100.00", "999999999999999999999.9" };
    static const f64 vals[] = { 0.0, 0.5, 0.4999999999999999, 0.5000000000000001, 0.05, 0.95, 0.9999999, 0.45, 0.55 };
    for (int t = 0; t < 1400; t++) {
        const char *dg = digs[t % 12];
        f64 v = vals[(t / 12) % 9];
        u8 nd = (u8)(t < 1080 ? '0' + (t / 108) % 10 : rnd() & 0xFF);
        u32 start = SCR + 0x1100 + (rnd() & 7), sign = SCR + 0x100, expo = (t & 1) ? SCR + 0x108 : 0;
        fill_rand(SCR, 0x2000);
        if (t % 9 == 4) for (u32 k = 1; k <= 3; k++) pp_st_u8(start - k, '0');   /* zero run before start */
        put_str(start, dg);
        u32 end = start + (u32)strlen(dg) - 1;
        pp_st_u8(sign, (u8)((t % 3) == 0 ? '-' : (t % 3) == 1 ? 0 : '+'));
        if (expo) pp_st_u32(expo, (u32)((s32)(rnd() % 600) - 300));
        snprintf(ctx, sizeof ctx, "direct(__round_helper \"%s\" v=%.17g nd=%u exp=%s sign=%u)", dg, v, nd, expo ? "ptr" : "NULL", pp_ld_u8(sign));
        PPArg r[6] = { AD(v), AI(expo), AI(start), AI(end), AI(nd), AI(sign) };
        D("__round_helper", ctx, 6, "diiiii", r);
    }
}

static void suite_gu(void)
{
    char ctx[96];
    for (int t = 0; t < 150; t++) {
        u32 m = SCR + 0x100 + 8 * (rnd() & 7), pn = SCR + 0x300;
        snprintf(ctx, sizeof ctx, "direct#%d", t);
        f32 l = rndf(-400, 0), r = rndf(1, 400), b = rndf(-300, 0), tt = rndf(1, 300), n = rndf(-10, 10), f = n + rndf(1, 2000);
        if (t == 0) { l = 0; r = 320; b = 0; tt = 240; n = -1; f = 1; }
        PPArg o[8] = { AI(m), AF(l), AF(r), AF(b), AF(tt), AF(n), AF(f), AF(t & 1 ? 1.0f : rndf(0.01f, 4)) };
        D("guOrtho", ctx, 8, "ifffffff", o);
        f32 nearp = rndf(0.5f, 100.f), farp = nearp + rndf(1.f, 20000.f);
        if (t == 1) { nearp = 0.5f; farp = 1.0f; }                 /* near+far <= 2 -> perspNorm 0xFFFF */
        if (t == 2) { nearp = 1e6f; farp = 3e9f; }                 /* tiny perspNorm -> clamp to 1 */
        PPArg p[7] = { AI(m), AI(t % 7 == 3 ? 0 : pn), AF(rndf(10, 120)), AF(rndf(0.5f, 2.5f)), AF(nearp), AF(farp), AF(t & 1 ? 1.0f : rndf(0.1f, 2)) };
        D("guPerspective", ctx, 7, "iifffff", p);
        PPArg k[10] = { AI(m), AF(rndf(-5000, 5000)), AF(rndf(-5000, 5000)), AF(rndf(-5000, 5000)),
                        AF(rndf(-5000, 5000)), AF(rndf(-5000, 5000)), AF(rndf(-5000, 5000)),
                        AF(rndf(-1, 1)), AF(rndf(-1, 1)), AF(rndf(-1, 1)) };
        if (t == 3) { k[4] = k[1]; k[5] = k[2]; k[6] = k[3]; }      /* eye == at: 1/0 path */
        D("guLookAtF", ctx, 10, "ifffffffff", k);
        PPArg id[1] = { AI(m) };
        D("guMtxIdent", ctx, 1, "i", id);
        D("guMtxIdentF", ctx, 1, "i", id);
        for (int i = 0; i < 16; i++) pp_st_f32(SCR + 0x500 + 4 * i, t < 20 ? bitsf(rnd()) : rndf(-40000, 40000));
        PPArg fl[2] = { AI(SCR + 0x500), AI(m) };
        D("guMtxF2L", ctx, 2, "ii", fl);
    }
}

static void suite_os(void)
{
    char ctx[96];
    const u32 Q = SCR + 0x600, BUF = SCR + 0x640, MP = SCR + 0x6C0, TH = SCR + 0x700;
    /* the ROM wakes a waiter when *(mq->mtqueue/fullqueue) != 0: synthetic queues
     * point both lists at a NULL-terminated empty list head in free RAM */
    for (int t = 0; t < 200; t++) {
        s32 cnt = 1 + (s32)(rnd() % 8);
        fill_rand(BUF, 0x40);
        pp_st_u32(TH, 0);
        pp_st_u32(Q + 0, TH); pp_st_u32(Q + 4, TH);
        pp_st_s32(Q + 8, (s32)(rnd() % (u32)(cnt + 1)));
        pp_st_s32(Q + 12, (s32)(rnd() % (u32)cnt));
        pp_st_s32(Q + 16, cnt);
        pp_st_u32(Q + 20, BUF);
        snprintf(ctx, sizeof ctx, "direct#%d(count=%d valid=%d first=%d)", t, cnt, pp_ld_s32(Q + 8), pp_ld_s32(Q + 12));
        PPArg s[3] = { AI(Q), AI(rnd()), AI(0) };
        D("osJamMesg", ctx, 3, "iii", s);       /* 0x800075E0 = send */
        D("osSendMesg", ctx, 3, "iii", s);      /* 0x80007440 = jam  */
        PPArg rv[3] = { AI(Q), AI(t & 1 ? MP : 0), AI(0) };
        D("osRecvMesg", ctx, 3, "iii", rv);
        PPArg c[3] = { AI(Q), AI(BUF), AI(cnt) };
        D("osCreateMesgQueue", ctx, 3, "iii", c);
        /* osSetEventMesg: random event incl. OS_EVENT_PRENMI (14) with shutdown flags */
        u32 ev = (t % 4 == 0) ? 14 : rnd() % 15;
        pp_st_u32(0x8002C36Cu, rnd() & 1);   /* __osShutdown */
        pp_st_u32(0x8002C350u, rnd() & 1);   /* gEventTypeFlag */
        pp_st_s32(Q + 8, 0);
        PPArg e[3] = { AI(ev), AI(Q), AI(rnd()) };
        D("osSetEventMesgAlt", ctx, 3, "iii", e);
        /* osScAddClient(sc, client, mq) on synthetic records */
        PPArg sc[3] = { AI(SCR + 0x1000), AI(SCR + 0x900), AI(Q) };
        pp_st_u32(SCR + 0x1000 + 0x260, rnd());
        D("osScAddClient", ctx, 3, "iii", sc);
        /* osGetThreadPri (decomp osPfsReAllocate): explicit thread and NULL (= running thread) */
        pp_st_s32(TH + 0x14, (s32)rnd());
        PPArg gp[1] = { AI(t & 1 ? TH : 0) };
        D("osPfsReAllocate", ctx, 1, "i", gp);
        static const u32 va[] = { 0x80000000u, 0x80123456u, 0x9FFFFFFFu, 0xA0000000u, 0xA07FFFFCu, 0xBFFFFFFFu };
        PPArg v[1] = { AI(va[t % 6] ^ (t >= 6 ? (rnd() & 0x00FFFFFCu) : 0)) };
        D("osVirtualToPhysical", ctx, 1, "i", v);
        /* VI time: random tick globals */
        pp_st_u32(PPS_gViTickCounter, rnd()); pp_st_u32(PPS_gViLastTick, pp_ld_u32(PPS_gViTickCounter) - (rnd() % 12));
        pp_st_u32(PPS_gScTimeEnabled, t & 1); pp_st_u32(PPS_gViAccumTotal, rnd()); pp_st_u32(PPS_gViAccumTime, rnd());
        if (t & 2) pp_st_f32(PPS_gScaleSecondsPerTick, rndf(1e-9f, 1e-6f));
        D("viUpdateTime", ctx, 0, "", NULL);
        D("viGetTimeToDeadline", ctx, 0, "", NULL);
        D("viDeadlinePassed", ctx, 0, "", NULL);
        PPArg uv[2] = { AI((s32)(rnd() % 64) - 32), AI((s32)(rnd() % 64) - 32) };
        D("update_viewport", ctx, 2, "ii", uv);
    }
    /* PI DMA (class 'b'): compare the OSIoMesg descriptor + return value only;
     * the ROM queues mb to the PI manager thread, the host DMAs synchronously */
    for (int t = 0; t < 8; t++) {
        const PPShim *s = pp_shim_lookup_name("__osPiRawStartDma");
        if (!s || !in_filter(s->name) || !gc_rom_data()) break;
        u32 mb = SCR + 0x800;
        g_cmp_lo = mb & 0x1FFFFFFF; g_cmp_hi = g_cmp_lo + 0x18;
        PPArg a[7] = { AI(mb), AI(t & 1), AI(0), AI(0x1000 + 0x100 * t), AI(SCR + 0x2000), AI(0x40), AI(Q) };
        pp_shim_mq_create(Q, BUF, 8);
        snprintf(ctx, sizeof ctx, "direct#%d(descriptor only)", t);
        /* REF: the post of mb to the PI manager's command queue (0x800075E0 /
         * 0x80007440, which would wake the PI thread = context switch) returns
         * 0 immediately; everything else is the ROM code */
        mipsi_set_hook(0x800075E0u, ret0_hook, NULL);
        mipsi_set_hook(0x80007440u, ret0_hook, NULL);
        differential(s, NULL, 7, "iiiiiii", a, PP_STACK_TOP, ctx, 0);
        mipsi_del_hook(0x800075E0u);
        mipsi_del_hook(0x80007440u);
        g_ndirect++;
        g_cmp_lo = 0; g_cmp_hi = GC_RDRAM_SIZE;
    }
}

/* class 'h' shims documented as RDRAM-neutral: the ROM routine must write no
 * RDRAM byte (mipsi drops MMIO, COP0 writes are ignored). */
static void suite_hw_neutral(void)
{
    static const char *names[] = { "osSetGlobalIntMask", "__osDisableInt", "__osRestoreInt", "osWritebackDCache",
                                   "__osSpGetStatus" };
    for (int i = 0; i < (int)(sizeof names / sizeof names[0]); i++) {
        const PPShim *s = pp_shim_lookup_name(names[i]);
        if (!s || !in_filter(s->name)) continue;
        for (int t = 0; t < 8; t++) {
            memcpy(g_snap, mipsi_mem, GC_RDRAM_SIZE);
            MipsCpu r; mipsi_init(&r);
            r.r[4] = SX(t == 0 ? 1 : (i == 3 ? (SCR + (rnd() & 0xFFF0)) : rnd()));
            r.r[5] = SX(rnd() & 0x3FFF);
            int rr = mipsi_call(&r, s->addr, 1000000);
            long nd = 0;
            for (u32 k = 0; k < GC_RDRAM_SIZE; k++) nd += mipsi_mem[k] != g_snap[k];
            memcpy(mipsi_mem, g_snap, GC_RDRAM_SIZE);
            Stat *st = &g_st[sidx(s)];
            if (rr != 0) { st->invalid++; continue; }
            if (nd == 0) st->dir_pass++;   /* the claim checked is "writes no RDRAM" */
            else { st->fail++; snprintf(st->first_fail, sizeof st->first_fail, "ROM wrote %ld RDRAM bytes", nd); }
        }
    }
}

/* ---- PPS_* address cross-check ------------------------------------------- */
static int addr_used(u32 fn, u32 size, u32 want)
{
    u32 hi[32] = {0}; int hv[32] = {0};
    for (u32 pc = fn; pc < fn + size; pc += 4) {
        u32 w = pp_ld_u32(pc), op = w >> 26, rs = (w >> 21) & 31, rt = (w >> 16) & 31;
        s32 imm = (s16)(w & 0xFFFF);
        if (op == 0x0F) { hi[rt] = (w & 0xFFFF) << 16; hv[rt] = 1; continue; }
        if (hv[rs] && (op == 0x09 || op == 0x23 || op == 0x2B || op == 0x31 || op == 0x39 || op == 0x21 || op == 0x25 || op == 0x35))
            if ((u32)(hi[rs] + (u32)imm) == want) return 1;
    }
    return 0;
}

static int check_addrs(void)
{
    static const struct { u32 want, fn, size; const char *what; } t[] = {
        { PPS_osEmptyMesgQueue, 0x80006A00u, 0x2C, "__osEmptyMesgQueue in osCreateMesgQueue" },
        { PPS_osRunningThread, 0x8000BE50u, 0x18, "__osRunningThread in osGetThreadPri" },
        { PPS_osEventStateTab, 0x80006E10u, 0xB4, "__osEventStateTab in osSetEventMesg" },
        { PPS_osPiMgrState, 0x80008630u, 0xBC, "__osPiMgrState in osPiStartDma" },
        { PPS_gViTickCounter, 0x800013F4u, 0xFC, "gViTickCounter in viUpdateTime" },
        { PPS_gViLastTick, 0x800013F4u, 0xFC, "gViLastTick" }, { PPS_gViFrameDelta, 0x800013F4u, 0xFC, "gViFrameDelta" },
        { PPS_gScTimeEnabled, 0x800013F4u, 0xFC, "gScTimeEnabled" }, { PPS_gViAccumTotal, 0x800013F4u, 0xFC, "gViAccumTotal" },
        { PPS_gViAccumTime, 0x800013F4u, 0xFC, "gViAccumTime" }, { PPS_gScaleSecondsPerTick, 0x800013F4u, 0xFC, "gScaleSecondsPerTick" },
        { PPS_osScElapsedTime, 0x800013F4u, 0xFC, "__osScElapsedTime" }, { PPS_osScDeltaTime, 0x800013F4u, 0xFC, "__osScDeltaTime" },
        { PPS_gViAccumTime, 0x80001578u, 0x44, "gViAccumTime in viGetTimeToDeadline" },
    };
    int bad = 0;
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++)
        if (!addr_used(t[i].fn, t[i].size, t[i].want)) { printf("FAIL address 0x%08X (%s) not referenced by the ROM code\n", t[i].want, t[i].what); bad++; }
    printf("%s data-address cross-check: %zu/%zu PPS_* addresses re-derived from ROM lui/lo pairs\n",
           bad ? "FAIL" : "PASS", sizeof t / sizeof t[0] - (size_t)bad, sizeof t / sizeof t[0]);
    return bad;
}

/* ---- chains: a top-level game function run NATIVELY the way production
 * runs it (registered C ports + shims; pp_prefer_ports = 1) vs the whole
 * ROM call tree in mipsi, from the same real dump. A callee with neither a
 * port nor a shim runs as ROM code here (counted: "rom" > 0 means the chain
 * is not fully native; production would hit a loud stub there). ---------- */
static const struct { const char *name, *dump; } g_chains[] = {
    { "race_init",     "${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz" },
    { "physics_collision_test", "${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz" },
    { "players_race_update",    "${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz" },
    { "players_frame_update",   "${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz" },
    { "hud_render",             "${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz" },
    { "camera_shake_start",     "${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz" },
    { "MP_TargetSpeed",         "${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz" },
    { "players_frame_update",   "${M64CTL}/ai_live.bin" },
    { "MP_TargetSpeed",         "${M64CTL}/ai_live.bin" },
    { "race_init",     "${M64CTL}/ai_live.bin" },
    { "menu_save_options",      "${ROOT}/gamecore/frontend/fixtures/mainmenu.bin.gz" },
    { "player_cleanup_slots",   "${ROOT}/gamecore/frontend/fixtures/car.bin.gz" },
};

static int run_chains(void)
{
    int bad = 0, run = 0;
    for (size_t i = 0; i < sizeof g_chains / sizeof g_chains[0]; i++) {
        if (!in_filter(g_chains[i].name)) continue;
        char path[1200];
        expand(g_chains[i].dump, path, sizeof path);
        uint8_t *d = load_dump(path);
        const PPPortInfo *p = pp_lookup_name(g_chains[i].name);
        const char *base = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
        if (!d || !p) { printf("CHAIN    %-24s @%-22s SKIP (%s)\n", g_chains[i].name, base, d ? "not ported" : "dump missing"); continue; }
        memcpy(mipsi_mem, d, GC_RDRAM_SIZE);
        memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
        memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
        MipsCpu r; mipsi_init(&r);
        g_nested = 1;
        int rr = mipsi_call(&r, p->addr, 400000000);
        memcpy(g_ref, mipsi_mem, GC_RDRAM_SIZE);
        long changed = 0;
        for (u32 k = 0; k < GC_RDRAM_SIZE; k++) changed += g_ref[k] != g_snap[k];
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        if (rr != 0) { printf("CHAIN    %-24s @%-22s INVALID (REF fault %s)\n", g_chains[i].name, base, r.fault_msg); g_nested = 0; continue; }
        pp_sp = PP_STACK_TOP;
        pp_prefer_ports = 1; g_native = 1; g_rom_fallbacks = 0;
        pp_shim_reset_counters();
        long pc0 = pp_port_calls;
        jmp_buf jb; PPRet cr; memset(&cr, 0, sizeof cr); int cf = 0;
        pp_fault_jmp = &jb;
        if (setjmp(jb) == 0) cr = p->fn(NULL); else cf = 1;
        pp_fault_jmp = NULL;
        pp_prefer_ports = 0; g_native = 0; g_nested = 0;
        long nd = 0; u32 first = 0;
        for (u32 k = 0; k < GC_RDRAM_SIZE; k++) if (mipsi_mem[k] != g_ref[k]) { if (!nd) first = k; nd++; }
        int retok = p->ret != 'i' || ((((u32)r.r[2] ^ cr.i) & (p->rbits == 32 ? 0xFFFFFFFFu : ((1u << p->rbits) - 1))) == 0);
        if (p->ret == 'f') { u32 v; memcpy(&v, &cr.f, 4); retok = r.f[0] == v; }
        int ok = !cf && nd == 0 && retok;
        run++;
        /* gate only chains that exercise shims; a pure game-port chain that
         * differs natively is a wave-1 port issue (docs/058 sec 3 "-n") */
        int gating = pp_shim_calls > 0;
        if (!ok && gating) bad++;
        printf("CHAIN    %-24s @%-22s %s  ROM changed %6ld B | native: %5ld port calls, %4ld shim calls (%ld hw), %ld rom-only callee calls%s%s",
               g_chains[i].name, base, ok ? "PASS" : gating ? "FAIL" : "XFAIL(no shim; game port)", changed, pp_port_calls - pc0, pp_shim_calls, pp_shim_hw_calls,
               g_rom_fallbacks, cf ? " | CAND fault: " : "", cf ? pp_fault_msg : "");
        if (nd) printf(" | diff %ld B first @0x80%06X", nd, first);
        printf("\n");
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    }
    printf("chains: %d run, %d FAIL (chains with >= 1 shim call gate)\n", run, bad);
    return bad;
}

int main(int argc, char **argv)
{
    const char *casefile = NULL;
    int maxdumps = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose++;
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) g_filter = argv[++i];
        else if (!strcmp(argv[i], "-m") && i + 1 < argc) maxdumps = atoi(argv[++i]);
        else casefile = argv[i];
    }
    g_snap = malloc(PP_MEM_SIZE); g_ref = malloc(PP_MEM_SIZE); g_cand = malloc(PP_MEM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_sp = PP_STACK_TOP;
    pp_prefer_ports = 0;
    if (gc_rom_load(NULL) != 0) printf("note: ROM image not found -> PI DMA descriptor suite skipped\n");
    for (int i = 1; i < pp_shim_count; i++)
        if (pp_shim_table[i - 1].addr >= pp_shim_table[i].addr) { printf("FAIL shim table not sorted at %d\n", i); return 1; }

    /* direct suites + address check on a fixture dump */
    char base[1200];
    expand("${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz", base, sizeof base);
    uint8_t *d = load_dump(base);
    int bad = 0;
    if (!d) printf("SKIP direct suites: %s missing\n", base);
    else {
        memcpy(mipsi_mem, d, GC_RDRAM_SIZE);
        memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
        bad += check_addrs();
        suite_mem(); suite_printf(); suite_math(); suite_libm_fcvt(); suite_gu(); suite_os(); suite_hw_neutral();
        printf("direct: %d differentials on %s\n", g_ndirect, strrchr(base, '/') + 1);
    }
    if (casefile) run_captures(casefile, maxdumps);
    bad += run_chains();

    printf("\n== per-shim verdicts (%d shims) ==\n", pp_shim_count);
    int np = 0, nf = 0, nu = 0, nh = 0;
    for (int i = 0; i < pp_shim_count; i++) {
        const PPShim *s = &pp_shim_table[i];
        if (!in_filter(s->name)) continue;
        Stat *st = &g_st[i];
        const char *v;
        int tested = st->cap_pass + st->dir_pass + st->fail;
        if (st->fail) { v = "FAIL"; nf++; }
        else if (tested) { v = "PASS"; np++; }
        else if (s->klass == 'h') { v = "HW"; nh++; }
        else { v = "UNTESTED"; nu++; }
        printf("%-8s %c 0x%08X %-22s capture %3d  direct %4d  (ROM wrote RAM in %4d)  invalid %3d  %s%s%s\n", v, s->klass, s->addr, s->name,
               st->cap_pass, st->dir_pass, st->wrote, st->invalid, s->identity ? s->identity : "",
               st->fail ? " | first fail: " : "", st->fail ? st->first_fail : "");
    }
    printf("\nshims: %d PASS, %d FAIL, %d UNTESTED, %d hardware-only (no ROM-runnable counterpart)\n", np, nf, nu, nh);
    if (nf || bad) { printf("FAIL shim oracle\n"); return 1; }
    printf("PASS shim oracle\n");
    return 0;
}
