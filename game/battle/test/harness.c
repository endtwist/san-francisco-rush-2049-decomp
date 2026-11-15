/* harness.c — differential validation of the battle/ovl2 decomp.
 *
 * For every case:
 *   1. load a real RDRAM dump (gzip, de-swapped or raw mupen word-swapped —
 *      auto-detected against image B's first words), optional documented
 *      state edits;
 *   2. reach the call context: either a direct call with explicit args, or
 *      run a ROM parent function in the oracle until the target is entered for
 *      the k-th time (captures real register args incl. IPA s-registers);
 *   3. REF  = run the original MIPS target from that context;
 *      CAND = run the decompiled C target (its not-yet-decompiled callees are
 *             executed by the oracle, bx_ext_oracle.c);
 *   4. PASS iff the whole 8 MB RDRAM image and the return value are identical.
 * The case also reports how many bytes REF changed (proves the path did work).
 */
#include "mipsi.h"
#include "../src/battle.h"
#include "../src/bx_ext.h"
#include "cases.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include <setjmp.h>
extern jmp_buf *bx_fault_jmp;
extern char bx_fault_msg[];

extern MipsCpu *bx_oracle_cpu;
extern int bx_oracle_faults;

static const char *g_fixdir = ".";
static const char *g_dumpdir = NULL;   /* -d: repo dumps/ (names containing '/') */

/* -------- ROM coverage per target (docs/059 levels) -------- */
static const struct { uint32_t start, size; } g_ext[] = {
#include "fn_extents.inc"
};
#define NEXT ((int)(sizeof g_ext / sizeof g_ext[0]))
static struct { uint8_t *cov; int cases, pass, wrote; char dumps[8][40]; int nd; uint64_t bytes; } g_tc[NEXT];
static int ext_index(uint32_t a) { for (int i = 0; i < NEXT; i++) if (g_ext[i].start == a) return i; return -1; }
static int is_cond_branch(uint32_t ins)
{
    uint32_t op = ins >> 26, rs = (ins >> 21) & 31, rt = (ins >> 16) & 31;
    if (op == 0x04 && rs == 0 && rt == 0) return 0;                 /* b */
    if (op == 0x01) return rt == 0x00 || rt == 0x01 || rt == 0x02 || rt == 0x03 ? 1 : 0; /* bal/bgezal: not cond */
    if ((op >= 0x04 && op <= 0x07) || (op >= 0x14 && op <= 0x17)) return 1;
    if (op == 0x11 && rs == 0x08) return 1;                          /* bc1t/f[l] */
    return 0;
}
static void cov_report(const uint8_t *mem)
{
    printf("---- ROM coverage (REF runs; branch outcomes = taken + not-taken seen / 2 x conditional branches)\n");
    for (int i = 0; i < NEXT; i++) {
        if (!g_tc[i].cov) continue;
        int nb = 0, no = 0, ni = (int)(g_ext[i].size / 4), ne = 0, dead = 0, nolive = 0;
        for (int k = 0; k < ni; k++) {
            uint32_t a = (g_ext[i].start & 0x1FFFFFFF) + 4u * (uint32_t)k;
            uint32_t ins = (uint32_t)mem[a] << 24 | mem[a + 1] << 16 | mem[a + 2] << 8 | mem[a + 3];
            uint8_t b = g_tc[i].cov[k];
            if (b & 1) ne++;
            if (is_cond_branch(ins)) {
                /* IDO float->unsigned: `andi rX,rX,0x78` then beql (flags clear:
                 * its fall-through = the IRIX retry arm) / bnez (inside the
                 * retry arm). The R4300 traps on the cvt first, so those
                 * outcomes are dead by hardware (docs/059 sec. 12). */
                uint32_t pa = a - 4;
                uint32_t prev = (uint32_t)mem[pa] << 24 | mem[pa + 1] << 16 | mem[pa + 2] << 8 | mem[pa + 3];
                int d = 0;
                if ((prev >> 26) == 0x0C && (prev & 0xFFFF) == 0x78) d = ((ins >> 26) == 0x14) ? 1 : 2;
                nb++; no += !!(b & 2) + !!(b & 4);
                dead += d;
                nolive += (d == 2) ? 0 : (d == 1) ? !!(b & 2) : !!(b & 2) + !!(b & 4);
            }
        }
        printf("COV %08X cases %d/%d wrote>0 %d dumps %d bytes %llu | branch outcomes %d/%d = %.0f%% (reachable %d/%d = %.0f%%) | insns %d/%d\n",
               g_ext[i].start, g_tc[i].pass, g_tc[i].cases, g_tc[i].wrote, g_tc[i].nd,
               (unsigned long long)g_tc[i].bytes, no, 2 * nb, nb ? 100.0 * no / (2 * nb) : 100.0,
               nolive, 2 * nb - dead, (2 * nb - dead) ? 100.0 * nolive / (2 * nb - dead) : 100.0, ne, ni);
        if (getenv("BX_COV_DETAIL"))
            for (int k = 0; k < ni; k++) {
                uint32_t a = (g_ext[i].start & 0x1FFFFFFF) + 4u * (uint32_t)k;
                uint32_t ins = (uint32_t)mem[a] << 24 | mem[a + 1] << 16 | mem[a + 2] << 8 | mem[a + 3];
                uint8_t b = g_tc[i].cov[k];
                if (!(b & 1)) printf("   unexec %08X\n", g_ext[i].start + 4u * (uint32_t)k);
                else if (is_cond_branch(ins) && (b & 6) != 6)
                    printf("   %s %08X\n", (b & 2) ? "never-fallthrough" : "never-taken", g_ext[i].start + 4u * (uint32_t)k);
            }
    }
}
static uint8_t *g_cov_mem;
uint8_t *mipsi_cov_last;

/* -------- dump loading -------- */
#define MAXD 16
static struct { char name[64]; uint8_t *mem; } g_dumps[MAXD];
static int g_ndumps;

static const uint8_t IMG_B_HEAD[12] = { 0x03, 0xE0, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x72, 0x00 };

uint8_t *load_dump(const char *name)
{
    for (int i = 0; i < g_ndumps; i++)
        if (!strcmp(g_dumps[i].name, name)) return g_dumps[i].mem;
    char path[1024];
    if (strchr(name, '/') && g_dumpdir) snprintf(path, sizeof path, "%s/%s", g_dumpdir, name);
    else snprintf(path, sizeof path, "%s/%s", g_fixdir, name);
    gzFile f = gzopen(path, "rb");
    if (!f) return NULL;
    uint8_t *m = calloc(1, MIPSI_MEM_SIZE);
    int n = gzread(f, m, MIPSI_RAM_SIZE);
    gzclose(f);
    if (n != (int)MIPSI_RAM_SIZE) { free(m); return NULL; }
    if (memcmp(m + 0x38A400, IMG_B_HEAD, 12) != 0) {
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) {
            uint8_t t0 = m[i], t1 = m[i + 1];
            m[i] = m[i + 3]; m[i + 1] = m[i + 2]; m[i + 2] = t1; m[i + 3] = t0;
        }
        if (memcmp(m + 0x38A400, IMG_B_HEAD, 12) != 0) {
            fprintf(stderr, "%s: image B not resident at 0x8038A400\n", name);
            free(m); return NULL;
        }
    }
    if (g_ndumps == MAXD) {          /* evict the oldest */
        free(g_dumps[0].mem);
        memmove(&g_dumps[0], &g_dumps[1], sizeof g_dumps[0] * (MAXD - 1));
        g_ndumps--;
    }
    if (g_ndumps < MAXD) {
        snprintf(g_dumps[g_ndumps].name, sizeof g_dumps[g_ndumps].name, "%s", name);
        g_dumps[g_ndumps].mem = m; g_ndumps++;
    }
    return m;
}

/* -------- helpers for case setup -------- */
void cpu_set_args(MipsCpu *c, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    c->r[4] = (uint64_t)(int64_t)(int32_t)a0; c->r[5] = (uint64_t)(int64_t)(int32_t)a1;
    c->r[6] = (uint64_t)(int64_t)(int32_t)a2; c->r[7] = (uint64_t)(int64_t)(int32_t)a3;
}
void cpu_set_reg(MipsCpu *c, int r, uint32_t v) { c->r[r] = (uint64_t)(int64_t)(int32_t)v; }
void cpu_stack_arg(MipsCpu *c, int i, uint32_t v)
{
    uint32_t p = ((uint32_t)c->r[29] + 0x10 + 4 * i) & 0x1FFFFFFF;
    mipsi_mem[p] = v >> 24; mipsi_mem[p + 1] = v >> 16; mipsi_mem[p + 2] = v >> 8; mipsi_mem[p + 3] = v;
}
uint32_t cpu_stack_word(MipsCpu *c, int off)
{
    uint32_t p = ((uint32_t)c->r[29] + off) & 0x1FFFFFFF;
    return (uint32_t)mipsi_mem[p] << 24 | mipsi_mem[p + 1] << 16 | mipsi_mem[p + 2] << 8 | mipsi_mem[p + 3];
}

/* -------- capture -------- */
static struct { uint32_t target; int want, seen; } g_cap;
static int cap_hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)c; (void)addr; (void)u;
    if (++g_cap.seen == g_cap.want) return 2;
    return 0;
}

/* OS-level services the oracle must not enter (thread switches / DMA).
 * Hooked identically for REF and CAND, so they cannot mask a difference in
 * the code under test. */
static const uint32_t g_noop_os[] = { 0 };

static void install_os_hooks(void) { (void)g_noop_os; }

static void trace_obs(MipsCpu *c, uint32_t t, uint32_t site, void *u)
{
    (void)u;
    fprintf(stderr, "  call %08X from %08X a0=%08X a1=%08X a2=%08X a3=%08X\n", t, site,
            (uint32_t)c->r[4], (uint32_t)c->r[5], (uint32_t)c->r[6], (uint32_t)c->r[7]);
}

/* -------- run one case -------- */
static uint8_t *g_ref, *g_cand, *g_pre;

static int run_case(const Case *k, int verbose)
{
    uint8_t *base = load_dump(k->dump);
    if (!base) {
        char path[1024]; FILE *t;
        if (strchr(k->dump, '/') && g_dumpdir) snprintf(path, sizeof path, "%s/%s", g_dumpdir, k->dump);
        else snprintf(path, sizeof path, "%s/%s", g_fixdir, k->dump);
        if ((t = fopen(path, "rb")) != NULL) { fclose(t); printf("FAIL %-28s fixture %s unreadable\n", k->name, k->dump); return 1; }
        printf("SKIP %-28s (fixture %s missing)\n", k->name, k->dump); return 0;
    }
    MipsCpu cpu;
    memcpy(g_pre, base, MIPSI_MEM_SIZE);
    mipsi_mem = g_pre; bx_mem = g_pre;
    mipsi_init(&cpu);
    mipsi_clear_hooks();
    install_os_hooks();
    if (k->setup) k->setup(&cpu);
    if (k->entry) {
        g_cap.target = k->target; g_cap.want = k->occurrence ? k->occurrence : 1; g_cap.seen = 0;
        mipsi_set_hook(k->target, cap_hook, NULL);
        mipsi_call(&cpu, k->entry, 200000000ull);
        if (cpu.fault != 2) {
            printf("FAIL %-28s capture: target 0x%08X not reached (%d/%d) %s\n", k->name,
                   k->target, g_cap.seen, g_cap.want, cpu.fault ? cpu.fault_msg : "");
            return 1;
        }
        mipsi_clear_hooks();
        install_os_hooks();
    }
    /* REF */
    memcpy(g_ref, g_pre, MIPSI_MEM_SIZE);
    memcpy(g_cand, g_pre, MIPSI_MEM_SIZE);
    MipsCpu ref = cpu;
    mipsi_mem = g_ref;
    uint64_t ic0 = ref.icount;
    if (getenv("BX_TRACE")) mipsi_set_call_observer(trace_obs, NULL);
    { extern uint32_t g_pctrace_lo, g_pctrace_hi; const char *e = getenv("BX_PCTRACE");
      if (e) sscanf(e, "%x-%x", &g_pctrace_lo, &g_pctrace_hi); }
    int ti = ext_index(k->target);
    if (ti >= 0) {
        if (!g_tc[ti].cov) g_tc[ti].cov = calloc(1, g_ext[ti].size / 4 + 1);
        static uint8_t tmpcov[0x4000];
        memset(tmpcov, 0, sizeof tmpcov);
        mipsi_cov = tmpcov; mipsi_cov_lo = g_ext[ti].start; mipsi_cov_hi = g_ext[ti].start + g_ext[ti].size;
        g_tc[ti].cases++;
        if (!g_cov_mem) { g_cov_mem = malloc(MIPSI_MEM_SIZE); memcpy(g_cov_mem, base, MIPSI_MEM_SIZE); }
    }
    int rr = mipsi_call(&ref, k->target, 200000000ull);
    mipsi_cov_last = mipsi_cov;
    mipsi_cov = NULL;
    uint64_t ref_ins = ref.icount - ic0;
    mipsi_set_call_observer(NULL, NULL);
    { extern uint32_t g_pctrace_lo; g_pctrace_lo = 0; }
    int ref_fpe = rr != 0 && strncmp(ref.fault_msg, "FPE", 3) == 0;
    if (rr != 0 && !ref_fpe) { printf("FAIL %-28s REF fault: %s\n", k->name, ref.fault_msg); return 1; }
    /* CAND */
    MipsCpu cand = cpu;
    mipsi_mem = g_cand; bx_mem = g_cand;
    bx_oracle_cpu = &cand;
    bx_oracle_faults = 0;
    bx_scratch_reset();
    CandRet cr = { 0, 0 };
    {
        jmp_buf jb; int faulted = 0;
        bx_fault_jmp = &jb;
        if (setjmp(jb) == 0) cr = k->adapter(&cand); else faulted = 1;
        bx_fault_jmp = NULL;
        if (ref_fpe || faulted) {
            if (ref_fpe && (faulted || bx_oracle_faults)) {
                printf("INVALID %-25s REF and C both stop the game thread (%s)\n", k->name, faulted ? bx_fault_msg : "C reached the ROM fault via a callee");
                return 0;
            }
            printf("FAIL %-28s %s\n", k->name, ref_fpe ? "REF faults (FPE) but the C did not" : "C faulted, REF did not");
            if (faulted) printf("   C: %s\n", bx_fault_msg);
            return 1;
        }
    }
    if (bx_oracle_faults) { printf("FAIL %-28s oracle faults in CAND\n", k->name); return 1; }
    /* compare */
    size_t ndiff = 0, nwritten = 0;
    uint32_t first = 0xFFFFFFFF;
    for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i++) {
        if (g_ref[i] != g_pre[i]) nwritten++;
        if (g_ref[i] != g_cand[i]) { if (first == 0xFFFFFFFF) first = i; ndiff++; }
    }
    int retbad = 0;
    if (k->ret == RET_V0 && (uint32_t)ref.r[2] != cr.v0) retbad = 1;
    if (k->ret == RET_F0 && ref.f[0] != cr.f0) retbad = 1;
    if (k->min_written && nwritten < k->min_written) {
        printf("FAIL %-28s REF wrote %zu bytes < required %u: path not exercised\n",
               k->name, nwritten, k->min_written);
        return 1;
    }
    if (ndiff || retbad) {
        printf("FAIL %-28s %zu bytes differ (first 0x%08X)%s\n", k->name, ndiff,
               first | 0x80000000u, retbad ? " RETURN differs" : "");
        if (verbose && ndiff) {
            int shown = 0;
            for (uint32_t i = first & ~3u; i < MIPSI_RAM_SIZE && shown < 24; i += 4) {
                if (memcmp(g_ref + i, g_cand + i, 4)) {
                    printf("   %08X pre %02X%02X%02X%02X ref %02X%02X%02X%02X cand %02X%02X%02X%02X\n",
                           i | 0x80000000u, g_pre[i], g_pre[i+1], g_pre[i+2], g_pre[i+3],
                           g_ref[i], g_ref[i+1], g_ref[i+2], g_ref[i+3],
                           g_cand[i], g_cand[i+1], g_cand[i+2], g_cand[i+3]);
                    shown++;
                }
            }
        }
        if (retbad) printf("   ret ref v0=%08X f0=%08X cand v0=%08X f0=%08X\n",
                           (uint32_t)ref.r[2], ref.f[0], cr.v0, cr.f0);
        return 1;
    }
    if (ti >= 0) {
        int seen = 0;
        extern uint8_t *mipsi_cov_last;
        for (uint32_t q = 0; q < g_ext[ti].size / 4; q++) g_tc[ti].cov[q] |= mipsi_cov_last[q];
        g_tc[ti].pass++;
        if (nwritten) g_tc[ti].wrote++;
        g_tc[ti].bytes += nwritten;
        for (int d = 0; d < g_tc[ti].nd; d++) if (!strcmp(g_tc[ti].dumps[d], k->dump)) seen = 1;
        if (!seen && g_tc[ti].nd < 8) snprintf(g_tc[ti].dumps[g_tc[ti].nd++], 40, "%s", k->dump);
    }
    printf("PASS %-28s ref %7llu insns, %6zu bytes written, identical\n", k->name,
           (unsigned long long)ref_ins, nwritten);
    return 0;
}

/* --scan <dumpfile> <entry-hex>: run a ROM function on a dump and list the
 * calls it makes (used to pick fixture frames that reach given branches). */
static void scan_obs(MipsCpu *c, uint32_t t, uint32_t site, void *u)
{
    (void)u;
    printf("%08X<-%08X(a0=%08X) ", t, site, (uint32_t)c->r[4]);
}
static int scan_mode(const char *file, uint32_t entry)
{
    const char *slash = strrchr(file, '/');
    char dir[1024];
    if (slash) { snprintf(dir, sizeof dir, "%.*s", (int)(slash - file), file); g_fixdir = dir; file = slash + 1; }
    uint8_t *m = load_dump(file);
    if (!m) { printf("cannot load\n"); return 1; }
    MipsCpu c; mipsi_init(&c); mipsi_mem = m; bx_mem = m;
    mipsi_set_call_observer(scan_obs, NULL);
    int r = mipsi_call(&c, entry, 200000000ull);
    printf("\n%s rc=%d insns=%llu %s\n", file, r, (unsigned long long)c.icount, c.fault ? c.fault_msg : "");
    return 0;
}


/* --trace <dumpdir-relative prefix> <first> <last>: emulator-vs-oracle check
 * on a per-frame RDRAM trace (docs/068 sec. 5). For each frame n: state n,
 * with the game loop's frame clock words (0x8002EB90 time, 0x8002EB94 frame
 * time), the controller records 0x8014A118, the two car records and the
 * player pos/matrix words (all computed by the game BEFORE the battle code
 * in frame n+1) taken from frame n+1, is run through the battle per-frame entry
 * points twice — ROM in mipsi (REF) and decompiled C (CAND, externals in the
 * oracle) — then (1) REF vs CAND over all 8 MB (the ROM-vs-C oracle) and
 * (2) REF vs the emulator's own frame n+1 over the battle-owned fields
 * (player weapon/ammo/health/last-hit/flags, HUD state, projectile pool and
 * its list heads). */
static const struct { uint32_t a, n; const char *nm; } g_trace_fields[] = {
    { 0x80152818u + 0x384u, 12, "P1 weapon/ammo/health/lasthit/flags" },
    { 0x80152818u + 0x3B8u + 0x384u, 12, "P2 weapon/ammo/health/lasthit/flags" },
    { 0x80399118u, 2, "HUD state[0..1]" },
    { 0x8039A520u, 0x18, "projectile list heads" },
    { 0x80399B60u, 24 * 0x68, "projectile pool" },
};
static int trace_mode(const char *prefix, int first, int last)
{
    int bad = 0;
    static const uint32_t ent[] = { 0x8038FCE0u, 0x80390F60u };
    for (int n = first; n < last; n++) {
        char a[256], b[256];
        snprintf(a, sizeof a, "%s_%03d.bin.gz", prefix, n);
        snprintf(b, sizeof b, "%s_%03d.bin.gz", prefix, n + 1);
        uint8_t *pre = load_dump(a), *emu;
        if (!pre) { printf("TRACE cannot load %s\n", a); return 1; }
        memcpy(g_pre, pre, MIPSI_MEM_SIZE);
        emu = load_dump(b);
        if (!emu) { printf("TRACE cannot load %s\n", b); return 1; }
        /* inputs the game computes before the battle code in frame n+1 */
        memcpy(g_pre + 0x2EB90, emu + 0x2EB90, 8);            /* clock */
        memcpy(g_pre + 0x14A118, emu + 0x14A118, 4 * 0x4C);   /* controller records */
        memcpy(g_pre + 0x14A250, emu + 0x14A250, 2 * 0x808);  /* car records (physics) */
        for (int p = 0; p < 2; p++)                            /* player pos + matrix */
            memcpy(g_pre + 0x152818 + 0x3B8 * p, emu + 0x152818 + 0x3B8 * p, 0x50);
        memcpy(g_ref, g_pre, MIPSI_MEM_SIZE);
        memcpy(g_cand, g_pre, MIPSI_MEM_SIZE);
        MipsCpu c0; mipsi_mem = g_ref; mipsi_init(&c0); mipsi_clear_hooks();
        int rf = 0;
        /* main-image per-player standings/score pass 0x800E6AF8 (its
         * 0x800E56F8 consumes and clears the last-hit word +0x388: battle
         * score rule, docs/068 sec. 6), run as ROM on both sides like any
         * external, before the battle code (it clears the previous frame's
         * hit, the frame's own hit survives into the dump) */
        { MipsCpu r = c0; rf |= mipsi_call(&r, 0x800E6AF8u, 200000000ull); }
        for (unsigned i = 0; i < 2; i++) { MipsCpu r = c0; rf |= mipsi_call(&r, ent[i], 200000000ull); }
        for (int p = 0; p < 2; p++) {
            MipsCpu r = c0;
            cpu_set_args(&r, 0x80152818u + 0x3B8u * (uint32_t)p + 0x2F0u, 1, 0, 0);
            rf |= mipsi_call(&r, 0x8038AA8Cu, 200000000ull);
        }
        MipsCpu cc = c0; mipsi_mem = g_cand; bx_mem = g_cand; bx_oracle_cpu = &cc; bx_oracle_faults = 0; bx_scratch_reset();
        { MipsCpu r = c0; rf |= mipsi_call(&r, 0x800E6AF8u, 200000000ull); }
        {
            jmp_buf jb; bx_fault_jmp = &jb;
            if (setjmp(jb) == 0) {
                b_8038FCE0_battle_frame();
                b_80390F60_pickups_frame();
                for (int p = 0; p < 2; p++)
                    b_8038AA8C_player_hud(0x80152818u + 0x3B8u * (uint32_t)p + 0x2F0u, 1, (uint32_t)c0.r[29] - 0x88);
            } else rf |= 2;
            bx_fault_jmp = NULL;
        }
        size_t nd = 0, nw = 0;
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i++) { nd += g_ref[i] != g_cand[i]; nw += g_ref[i] != g_pre[i]; }
        if (getenv("BX_TRACE_OUT")) {        /* REF state after frame n, for inspection */
            char o[512]; FILE *f;
            snprintf(o, sizeof o, "%s_%03d.bin", getenv("BX_TRACE_OUT"), n + 1);
            if ((f = fopen(o, "wb")) != NULL) { fwrite(g_ref, 1, MIPSI_RAM_SIZE, f); fclose(f); }
        }
        printf("TRACE %s -> %03d  ROM-vs-C: %s (%zu bytes written, %zu differ)%s\n", a, n + 1,
               nd ? "FAIL" : "identical", nw, nd, rf ? " [fault]" : "");
        bad += nd != 0 || rf;
        for (unsigned f = 0; f < sizeof g_trace_fields / sizeof g_trace_fields[0]; f++) {
            uint32_t o = g_trace_fields[f].a & 0x7FFFFF, k = g_trace_fields[f].n, d = 0, first = 0, ch = 0;
            for (uint32_t i = 0; i < k; i++) {
                if (g_ref[o + i] != emu[o + i]) { if (!d) first = i; d++; }
                if (emu[o + i] != g_pre[o + i]) ch++;
            }
            printf("      %-38s emulator changed %4u B, oracle %s", g_trace_fields[f].nm, ch, d ? "MISMATCH" : "matches");
            if (d) printf(" (%u B, first +0x%X: emu %02X ref %02X)", d, first, emu[o + first], g_ref[o + first]);
            printf("\n");
            bad += d != 0;
        }
    }
    printf("TRACE %d frames, %d problems\n", last - first, bad);
    return bad ? 1 : 0;
}

int main(int argc, char **argv)
{
    int verbose = 0;
    if (argc >= 4 && !strcmp(argv[1], "--scan")) return scan_mode(argv[2], (uint32_t)strtoul(argv[3], NULL, 16));
    if (argc >= 5 && !strcmp(argv[1], "--trace")) {
        for (int i = 5; i + 1 < argc; i++) if (!strcmp(argv[i], "-d")) g_dumpdir = argv[i + 1];
        g_ref = malloc(MIPSI_MEM_SIZE); g_cand = malloc(MIPSI_MEM_SIZE); g_pre = malloc(MIPSI_MEM_SIZE);
        return trace_mode(argv[2], atoi(argv[3]), atoi(argv[4]));
    }
    const char *only = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) verbose = 1;
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) g_fixdir = argv[++i];
        else if (!strcmp(argv[i], "-d") && i + 1 < argc) g_dumpdir = argv[++i];
        else only = argv[i];
    }
    g_ref = malloc(MIPSI_MEM_SIZE); g_cand = malloc(MIPSI_MEM_SIZE); g_pre = malloc(MIPSI_MEM_SIZE);
    int fails = 0, n = 0;
    for (int i = 0; g_cases[i].name; i++) {
        if (only && !strstr(g_cases[i].name, only)) continue;
        n++;
        fails += run_case(&g_cases[i], verbose);
    }
    for (int i = 0; g_cases2[i].name; i++) {
        if (only && !strstr(g_cases2[i].name, only)) continue;
        n++;
        fails += run_case(&g_cases2[i], verbose);
    }
    for (int i = 0; g_cases3[i].name; i++) {
        if (only && !strstr(g_cases3[i].name, only)) continue;
        n++;
        fails += run_case(&g_cases3[i], verbose);
    }
    for (int i = 0; g_cases4[i].name; i++) {
        if (only && !strstr(g_cases4[i].name, only)) continue;
        n++;
        fails += run_case(&g_cases4[i], verbose);
    }
    fails += run_static_checks(g_fixdir, only);
    if (g_cov_mem && !getenv("BX_NOCOV")) cov_report(g_cov_mem);
    printf("%d cases, %d failed\n", n, fails);
    return fails ? 1 : 0;
}
