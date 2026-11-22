/* ============================================================================
 * Differential validation harness for game/frontend ports.
 *
 * For each scenario:
 *   1. load a real RDRAM dump taken by the emulator at that screen
 *   2. apply scenario pokes (input words, selection, flags ...)
 *   3. REF : run the ROM's own machine code for the function (mipsi oracle)
 *   4. PORT: run the native C port on an identical copy
 *   5. every call to a function outside the scenario's exec set is
 *      intercepted on both sides, logged (target + the argument registers
 *      that callee consumes, per fe_sig) and answered by the same model
 *   6. PASS iff call logs are identical AND all 8 MB of RDRAM are identical
 *      afterwards (the virtual-stack range is excluded).
 *   7. .unlike: the REF result must differ from the named (idle) scenario's,
 *      so an input scenario that takes no new path FAILS.
 *   8. flows: frame return values must match; with .emu the distinct states on
 *      rendered frames must equal the emulator trace.
 * ==========================================================================*/
#include "mipsi.h"
#include "mirror/fe_cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef uint64_t u64;

#define EXEC_ALL_OVL1 1u   /* exec entry: every ovl1 function runs */
typedef struct { u32 addr; u8 size; u32 val; } Poke;
typedef struct { u32 addr; u32 v0; f32 f0; } Ret;
typedef struct {
    const char *name;
    const char *dump;          /* fixture base name */
    u32 fn;
    u32 args[4];
    u32 exec[32];              /* functions that run (ROM code / native) */
    Poke pokes[24];
    Ret rets[16];              /* model return values for intercepted calls */
    int frames;                /* >0: multi-frame flow; fn called once per frame */
    u32 ctlseq[48];            /* controller edge word poked before each frame */
    /* scenario name whose REF result (call log + RDRAM + steps) this one must
     * NOT reproduce: proves the poked input really takes a different path */
    const char *unlike;
    /* flows only: expected sequence of distinct game states VISIBLE at
     * rendered frames, from the emulator trace (fixtures/nav_trace.log).
     * 0x800FD464 returns 1 only when it rendered (state == next after the
     * handlers); a state whose handler requests a change at once returns 0 and
     * the main loop (0x80002514) calls the frame function again without a VI,
     * so the emulator's per-VI sampler never sees it. */
    u32 emu[8];
} Scenario;

#include "autosig.inc"
static int autosig_find(u32 a)
{
    for (int i = 0; autosig[i].addr; i++) if (autosig[i].addr == a) return i;
    return -1;
}

/* ---------------- call log ---------------- */
typedef struct { u32 target; u32 a[4]; u32 f[2]; u32 stk[4]; u8 nosig; } LogE;
#define MAXLOG 65536
typedef struct { LogE e[MAXLOG]; int n; } Log;
static Log logs[2];
static Log *curlog;
static const Scenario *cursc;
static int unmodelled;          /* a partial model hit a path it does not cover */

static int in_exec(u32 a)
{
    for (int i = 0; i < 32 && cursc->exec[i]; i++) {
        if (cursc->exec[i] == a) return 1;
        if (cursc->exec[i] == EXEC_ALL_OVL1 && a >= 0x8038A400u && a < 0x803AF980u) return 1;
    }
    return 0;
}

static FeRet model(u32 target, const FeCall *c)
{
    const FeSig *s = fe_sig(target);
    if (curlog->n < MAXLOG) {
        LogE *e = &curlog->e[curlog->n++];
        memset(e, 0, sizeof *e);
        e->target = target;
        int ai = autosig_find(target);
        if (!s && ai >= 0) {   /* heuristic signature (test/autosig.inc) */
            for (int i = 0; i < 4; i++) if (autosig[ai].amask & (1 << i)) e->a[i] = c->a[i];
            if (autosig[ai].fmask & 1) e->f[0] = fe_f2u(c->f12);
            if (autosig[ai].fmask & 2) e->f[1] = fe_f2u(c->f14);
        } else if (!s) {   /* unknown callee: log every arg register (exact for T3) */
            e->nosig = 1;
            for (int i = 0; i < 4; i++) e->a[i] = c->a[i];
            e->f[0] = fe_f2u(c->f12); e->f[1] = fe_f2u(c->f14);
        }
        else {
            for (int i = 0; i < 4; i++) if (s->amask & (1 << i)) e->a[i] = c->a[i];
            if (s->fmask & 1) e->f[0] = fe_f2u(c->f12);
            if (s->fmask & 2) e->f[1] = fe_f2u(c->f14);
            for (int i = 0; i < s->nstack && i < 4; i++) e->stk[i] = fe_r32(c->sp + 0x10 + 4 * (u32)i);
            if (target == 0x800B4360u || target == 0x80004990u) {   /* sprintf: varargs consumed = conversions in fmt */
                int nconv = 0;
                for (u32 k = 0; k < 64; k++) {
                    u8 ch = fe_r8(c->a[1] + k);
                    if (!ch) break;
                    if (ch == '%') { if (fe_r8(c->a[1] + k + 1) == '%') k++; else nconv++; }
                }
                if (nconv < 2) e->a[3] = 0;
                if (nconv < 1) e->a[2] = 0;
            }
        }
    }
    FeRet r = {0, 0.0f};
    for (int i = 0; i < 16 && cursc->rets[i].addr; i++)
        if (cursc->rets[i].addr == target) { r.v0 = cursc->rets[i].v0; r.f0 = cursc->rets[i].f0; }
    if (target == 0x800CCEFCu) {
        /* partial model of 0x800CCEFC (load player's car object): its first
         * block is  v = *(*(a0) + 0x2C); if (v) return 1;  with no side effects
         * (ROM 0x800CCF34..0x800CCF48). Only that path is modelled; anything
         * else marks the scenario as relying on an unmodelled path (FAIL). */
        u32 o = fe_r32(c->a[0]);
        if (o >= 0x80000000u && o < 0x80800000u && fe_r32(o + 0x2Cu)) r.v0 = 1;
        else unmodelled = 1;
    }
    if (target == 0x80007C68u) {           /* memcpy: perform it (libc semantics) */
        for (u32 i = 0; i < c->a[2]; i++) fe_w8(c->a[0] + i, fe_r8(c->a[1] + i));
        r.v0 = c->a[0];
    }
    return r;
}

static int ref_hook(u32 target, Cpu *c, void *ud)
{
    (void)ud;
    if (in_exec(target)) return 0;
    FeCall call;
    for (int i = 0; i < 4; i++) call.a[i] = c->r[4 + i];
    call.f12 = mipsi_getf(c, 12); call.f14 = mipsi_getf(c, 14);
    call.sp = c->r[29];
    FeRet r = model(target, &call);
    c->r[2] = r.v0;
    mipsi_setf(c, 0, r.f0);
    return 1;
}

static int port_filter(u32 a) { return in_exec(a); }

static void apply_pokes(const Scenario *s)
{
    for (int i = 0; i < 24 && s->pokes[i].size; i++) {
        const Poke *p = &s->pokes[i];
        if (p->size == 1) fe_w8(p->addr, p->val);
        else if (p->size == 2) fe_w16(p->addr, p->val);
        else fe_w32(p->addr, p->val);
    }
}

static u32 fe_r32_of(const FeMem *m, u32 a)
{
    const u8 *p = &m->rdram[a - 0x80000000u];
    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}
static const char *fixdir = ".";
static int filtered;   /* a scenario-name filter was given */
static struct { const char *name; u64 h; } fps[256];
static int nfps;
static void fp_store(const char *n, u64 h) { if (nfps < 256) { fps[nfps].name = n; fps[nfps].h = h; nfps++; } }
static int fp_find(const char *n) { for (int i = nfps - 1; i >= 0; i--) if (!strcmp(fps[i].name, n)) return i; return -1; }
static int is_t1;
static FeMem *base, *mref, *mport, *mpre;
static char loaded[256];

static int load_base(const char *name)
{
    if (!strcmp(loaded, name)) return 0;
    char p[1024];
    snprintf(p, sizeof p, "%s/%s.bin", fixdir, name);
    if (fe_mem_load_dump(base, p) < 0) return -1;
    snprintf(loaded, sizeof loaded, "%s", name);
    return 0;
}

static void print_log_entry(const char *tag, const LogE *e)
{
    const FeSig *s = fe_sig(e->target);
    fprintf(stderr, "    %s %08X %-22s a=%08X,%08X,%08X,%08X f=%08X,%08X stk=%08X,%08X%s\n", tag,
            e->target, s ? s->name : "?", e->a[0], e->a[1], e->a[2], e->a[3], e->f[0], e->f[1],
            e->stk[0], e->stk[1], e->nosig ? " NOSIG" : "");
}

static int run(const Scenario *s, int verbose)
{
    cursc = s;
    if (load_base(s->dump) < 0) { printf("SKIP %-28s (fixture %s missing)\n", s->name, s->dump); return 0; }
    fe_mem_copy(mref, base); fe_mem_copy(mport, base);

    /* REF */
    fe_mem_select(mref); apply_pokes(s);
    logs[0].n = 0; curlog = &logs[0];
    Cpu c; memset(&c, 0, sizeof c);
    int nframes = s->frames > 0 ? s->frames : 1;
    u32 ref_states[48] = {0}, port_states[48] = {0}, ref_rets[48] = {0}, port_rets[48] = {0};
    unmodelled = 0;
    long steps = 0;
    for (int fr = 0; fr < nframes; fr++) {
        if (s->frames > 0) { fe_w32(0x8015694Cu, s->ctlseq[fr]); fe_w32(0x8014A11Cu, s->ctlseq[fr]); }
        for (int i = 0; i < 4; i++) c.r[4 + i] = s->args[i];
        c.r[29] = FE_STACK_TOP;
        int rc = mipsi_call(&c, s->fn, ref_hook, 0, 5000000);
        if (rc < 0) { printf("FAIL %-28s (interpreter error %d)\n", s->name, rc); return 1; }
        steps += c.steps;
        ref_states[fr] = fe_r32(0x801174B4u);
        ref_rets[fr] = c.r[2];
    }
    c.steps = steps;
    u32 ref_v0 = c.r[2];

    /* PORT */
    fe_mem_select(mport); apply_pokes(s);
    logs[1].n = 0; curlog = &logs[1];
    fe_ext_handler = model; fe_native_filter = port_filter;
    mport->sp = FE_STACK_TOP;
    const FeNative *n = fe_native_find(s->fn);
    FeT3Fn t3 = n ? 0 : fe_t3_find(s->fn);
    if (!n && !t3) { printf("FAIL %-28s (no native/T3 port registered)\n", s->name); return 1; }
    is_t1 = n != 0;
    FeCall call; memset(&call, 0, sizeof call);
    for (int i = 0; i < 4; i++) call.a[i] = s->args[i];
    call.sp = FE_STACK_TOP;
    FeRet pr = {0, 0};
    for (int fr = 0; fr < nframes; fr++) {
        if (s->frames > 0) { fe_w32(0x8015694Cu, s->ctlseq[fr]); fe_w32(0x8014A11Cu, s->ctlseq[fr]); }
        mport->sp = FE_STACK_TOP;
        pr = n ? n->fn(&call) : fe_t3_enter(t3, &call);
        port_states[fr] = fe_r32(0x801174B4u);
        port_rets[fr] = pr.v0;
    }
    fe_ext_handler = 0; fe_native_filter = 0;

    int bad = 0;
    const FeSig *fs = fe_sig(s->fn);
    if (fs && fs->ret == 1 && pr.v0 != ref_v0) { fprintf(stderr, "  v0 mismatch ref=%08X port=%08X\n", ref_v0, pr.v0); bad = 1; }
    /* compare logs */
    int nl = logs[0].n > logs[1].n ? logs[0].n : logs[1].n;
    for (int i = 0; i < nl; i++) {
        LogE *a = i < logs[0].n ? &logs[0].e[i] : 0, *b = i < logs[1].n ? &logs[1].e[i] : 0;
        if (!a || !b || memcmp(a, b, sizeof *a) || (a->nosig && is_t1)) {
            fprintf(stderr, "  call #%d differs:\n", i);
            if (a) print_log_entry("ref ", a); else fprintf(stderr, "    ref  (none)\n");
            if (b) print_log_entry("port", b); else fprintf(stderr, "    port (none)\n");
            bad = 1; break;
        }
    }
    /* compare memory */
    int ndiff = 0;
    for (u32 i = 0; i < FE_RDRAM_SIZE; i++) {
        if (mref->rdram[i] != mport->rdram[i]) {
            if (ndiff < 8) fprintf(stderr, "  mem %08X ref=%02X port=%02X\n", 0x80000000u + i, mref->rdram[i], mport->rdram[i]);
            ndiff++;
        }
    }
    if (ndiff) { fprintf(stderr, "  %d differing bytes\n", ndiff); bad = 1; }
    if (mref->bad_access || mport->bad_access) {
        fprintf(stderr, "  out-of-map accesses ref=%u (last %08X) port=%u (last %08X)\n",
                mref->bad_access, mref->last_bad, mport->bad_access, mport->last_bad);
        bad = 1;
    }
    if (unmodelled) { fprintf(stderr, "  scenario reached an unmodelled path of a partial callee model\n"); bad = 1; }
    if (s->frames > 0) {
        printf("     flow states ref :"); for (int fr = 0; fr < nframes; fr++) printf(" %X%s", ref_states[fr], ref_rets[fr] ? "" : "*"); printf("   (* = frame not rendered)\n");
        printf("     flow states port:"); for (int fr = 0; fr < nframes; fr++) printf(" %X%s", port_states[fr], port_rets[fr] ? "" : "*"); printf("\n");
        if (memcmp(ref_states, port_states, sizeof ref_states)) bad = 1;
        if (memcmp(ref_rets, port_rets, sizeof ref_rets)) { fprintf(stderr, "  frame return values differ\n"); bad = 1; }
        if (s->emu[0]) {
            /* distinct states visible at rendered frames, starting from the dump's state */
            u32 vis[16]; int nv = 0;
            vis[nv++] = fe_r32_of(base, 0x801174B4u);
            for (int fr = 0; fr < nframes; fr++)
                if (ref_rets[fr] && ref_states[fr] != vis[nv - 1] && nv < 16) vis[nv++] = ref_states[fr];
            int ne = 0; while (ne < 8 && s->emu[ne]) ne++;
            int ok = nv == ne;
            for (int i = 0; ok && i < ne; i++) ok = vis[i] == s->emu[i];
            printf("     visible states  :"); for (int i = 0; i < nv; i++) printf(" %X", vis[i]);
            printf("   emulator trace:"); for (int i = 0; i < ne; i++) printf(" %X", s->emu[i]);
            printf("  %s\n", ok ? "MATCH" : "MISMATCH");
            if (!ok) bad = 1;
        }
    }
    /* fingerprint of the REF run (what the ROM code did) */
    u64 h = 1469598103934665603ull;
    for (int i = 0; i < logs[0].n; i++) {
        const u8 *b = (const u8 *)&logs[0].e[i];
        for (size_t k = 0; k < sizeof(LogE); k++) h = (h ^ b[k]) * 1099511628211ull;
    }
    /* only what the code wrote: bytes that differ from the post-poke start state */
    fe_mem_copy(mpre, base); fe_mem_select(mpre); apply_pokes(s);
    for (u32 i = 0; i < FE_RDRAM_SIZE; i++)
        if (mref->rdram[i] != mpre->rdram[i]) h = (h ^ ((u64)i << 8 | mref->rdram[i])) * 1099511628211ull;
    h = (h ^ (u64)c.steps) * 1099511628211ull;
    fp_store(s->name, h);
    if (s->unlike) {
        int k = fp_find(s->unlike);
        if (k < 0) {   /* a name filter may have skipped it; in a full run it is an error */
            fprintf(stderr, "  'unlike' scenario %s not run before this one%s\n", s->unlike, filtered ? " (filtered: check skipped)" : "");
            if (!filtered) bad = 1;
        }
        else if (fps[k].h == h) { fprintf(stderr, "  input takes NO new path: ROM result identical to %s\n", s->unlike); bad = 1; }
    }
    printf("%s %-28s %s calls=%d steps=%ld\n", bad ? "FAIL" : "PASS", s->name, is_t1 ? "T1" : "T3", logs[0].n, c.steps);
    if (verbose) for (int i = 0; i < logs[0].n; i++) print_log_entry("call", &logs[0].e[i]);
    return bad;
}

#include "scenarios.inc"
#include "fnsizes.inc"

/* coverage: executed ROM instructions of each function under test */
#define COVMAX 96
static struct { u32 fn, size; u8 *hit; } cov[COVMAX];
static int ncov;
static u32 fn_size(u32 a) { for (int i = 0; fnsizes[i].addr; i++) if (fnsizes[i].addr == a) return fnsizes[i].size; return 0; }
static void cov_trace(u32 pc)
{
    for (int i = 0; i < ncov; i++)
        if (pc >= cov[i].fn && pc < cov[i].fn + cov[i].size) { cov[i].hit[(pc - cov[i].fn) / 4] = 1; return; }
}
static void cov_add(u32 fn)
{
    for (int i = 0; i < ncov; i++) if (cov[i].fn == fn) return;
    u32 sz = fn_size(fn);
    if (!sz || ncov >= COVMAX) return;
    cov[ncov].fn = fn; cov[ncov].size = sz; cov[ncov].hit = calloc(sz / 4, 1); ncov++;
}
static void cov_report(void)
{
    printf("coverage of ROM instructions executed by the scenarios (per function under test):\n");
    for (int i = 0; i < ncov; i++) {
        u32 n = cov[i].size / 4, h = 0;
        for (u32 k = 0; k < n; k++) h += cov[i].hit[k];
        printf("  %08X  %4u/%4u instrs  %5.1f%%\n", cov[i].fn, h, n, 100.0 * h / n);
        const char *dump = getenv("FE_COVDUMP");   /* list executed PCs of one function */
        if (dump && strtoul(dump, 0, 16) == cov[i].fn)
            for (u32 k = 0; k < n; k++) if (cov[i].hit[k]) printf("    hit %08X\n", cov[i].fn + 4 * k);
    }
}

int main(int argc, char **argv)
{
    int verbose = 0; const char *only = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) verbose = 1;
        else if (!strcmp(argv[i], "-d") && i + 1 < argc) fixdir = argv[++i];
        else { only = argv[i]; filtered = 1; }
    }
    mipsi_trace = cov_trace;
    base = fe_mem_new(); mref = fe_mem_new(); mport = fe_mem_new(); mpre = fe_mem_new();
    int fails = 0, n = 0;
    for (const Scenario *s = scenarios; s->name; s++) {
        if (only && !strstr(s->name, only)) continue;
        cov_add(s->fn);
        for (int k = 0; k < 32 && s->exec[k]; k++) if (s->exec[k] != EXEC_ALL_OVL1) cov_add(s->exec[k]);
        fails += run(s, verbose); n++;
    }
    cov_report();
    printf("%d scenarios, %d failed\n", n, fails);
    return fails ? 1 : 0;
}
