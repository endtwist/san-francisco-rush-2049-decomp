/* tools/render/rdl_frame_oracle.c — ROM-vs-C oracle for the whole per-frame
 * gfx-task build.
 *
 *   rdl_frame_oracle CASEFILE [-v] [-q]
 *   rdl_frame_oracle DUMP [poke=ADDR:SIZE:HEX[,..]] [steps=bde] [-v]
 *
 * Case line:  DUMP [poke=ADDR:SIZE:HEX,..] [str=ADDR:TEXT] [steps=b|d|e combos] [name=LABEL] [xfail]
 *             DUMP call=ADDR args=K:V,K:V.. [str=..] [poke=..] [name=..]   (one function)
 *   call=: instead of the frame build, ONE function: REF = ROM ADDR in mipsi
 *   with the args as o32 slots (a0..a3, then the caller's outgoing area at
 *   sp+16; K = i (word), d (double) or l (64-bit int): 8-aligned slot pair, hex bits),
 *   shadow stacks (scratch) filled with 0xA5 on both sides,
 *   C = pp_call(ADDR) through the production dispatch with the same PPArgs.
 *   hook=1 routes 0x8009EBC0 through the app's host-view hook (4:3 = ROM).
 *   str= writes a NUL-terminated string (TEXT: '_' = space) before both runs.
 *
 * One differential:
 *   S   = the dump (big-endian 8 MB), with the frame's own index toggles undone
 *         (frame index 0x8015F72D = the newest complete task, 2D-list index
 *         0x8012E6C0 = the one before it, 2D cursor 0x80149438 = 0), then pokes
 *   REF = the ROM machine code in mipsi: frame begin 0x800EDDC0, prep 0x800B811C,
 *         draw 0x800A04C4(0), end 0x800EDACC — every callee is ROM code except
 *         the libultra thread/message/VI-hardware calls, which go to the SAME
 *         host shims the production build uses (pp_shim_lookup; class 'h'
 *         no-ops, the message-queue shims) — they have no game semantics
 *   C   = rdl_live_build(RDL_LIVE_ALL) on S: the PRODUCTION dispatch (hand >
 *         merged registry > host shim > loud stub; no ROM code anywhere)
 *   PASS iff all 8 MB are identical afterwards and neither side faulted.
 * A loud stub in the C chain shows up as a difference (the ROM does the work).
 * The report breaks differences down by region (main DL, 2D list, matrix pool,
 * OSTask, other) and lists the stubs the C chain hit.
 */
#include "rdl.h"
#include "rdl_live.h"
#include "pp_rt.h"
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
const PPPortInfo *const *rdl_hud_vararg_ports(void);
#include "mipsi.h"
#include "../../game/runtime/shims/pp_shims.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include <setjmp.h>
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];
void pp_port_reset(void);

#define A_FRAMEIDX 0x8015F72Du
#define A_GFX2P    0x80149438u
#define A_GFX2IDX  0x8012E6C0u
#define A_GFX2BASE 0x80124FE8u
#define A_TASKREC  0x80156BE0u
#define A_GFXP     0x801497C8u

static int g_verbose, g_quiet;

static uint8_t *load_dump(const char *path)
{
    gzFile f = gzopen(path, "rb");
    if (!f) return NULL;
    uint8_t *d = calloc(1, GC_RDRAM_SIZE);
    int n = gzread(f, d, GC_RDRAM_SIZE);
    gzclose(f);
    if (n < 0x400000) { free(d); return NULL; }
    uint32_t le = ((uint32_t)d[3] << 24) | (d[2] << 16) | (d[1] << 8) | d[0];
    if ((le & 0xFFFFFF00u) == 0x3C1A8000u)
        for (size_t i = 0; i + 4 <= GC_RDRAM_SIZE; i += 4) {
            uint8_t a = d[i], b = d[i + 1];
            d[i] = d[i + 3]; d[i + 1] = d[i + 2]; d[i + 2] = b; d[i + 3] = a;
        }
    return d;
}
static uint32_t be32(const uint8_t *r, uint32_t a)
{
    a &= 0x7FFFFFu;
    return ((uint32_t)r[a] << 24) | ((uint32_t)r[a + 1] << 16) | ((uint32_t)r[a + 2] << 8) | r[a + 3];
}

/* ---- REF: libultra thread/message/VI calls -> the production host shims -- */
static long g_ref_shim_calls;
static int ref_shim_hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)u;
    const PPShim *s = pp_shim_lookup(addr);
    g_ref_shim_calls++;
    if (!s) { c->r[2] = 0; return 1; }   /* VI hardware no-op (0x80007D20) */
    const char *sig = s->info ? s->info->sig : "iiii";
    PPArg a[4];
    int n = (int)strlen(sig);
    if (n > 4) n = 4;
    for (int i = 0; i < n; i++) a[i] = pp_ai((uint32_t)c->r[4 + i]);
    PPRet r = pp_shim_invoke(s, n, sig, a);
    c->r[2] = (uint64_t)(int64_t)(int32_t)r.i;
    return 1;
}
/* ROM addresses forwarded to the host shims on the REF side: the libultra
 * calls of the frame build that touch threads, message queues or VI hardware
 * (the frame build's game logic never runs through these). */
static const uint32_t k_ref_hooks[] = {
    0x80007270u,   /* osRecvMesg                                   */
    0x800075E0u,   /* osSendMesg (decomp "osJamMesg")              */
    0x80007440u,   /* osJamMesg  (decomp "osSendMesg")             */
    0x80007080u,   /* osStartThread                                */
    0x8000BD90u,   /* osStopThread (decomp "osPfsChecker_full")    */
    0x80007D20u,   /* osViSetSpecialFeatures (VI registers only)   */
    0x80006DA0u,   /* osSetIntMask                                 */
    0x80007790u,   /* osViGetCurrentFramebuffer                    */
    0x800077D0u,   /* osViGetNextFramebuffer                       */
};

typedef struct { uint32_t addr, size, val; } Poke;
typedef struct { uint32_t addr; char text[128]; } StrPoke;
typedef struct { char k; uint64_t v; } CallArg;
static StrPoke g_str[8]; static int g_nstr;
static uint32_t g_call; static CallArg g_cargs[12]; static int g_ncargs;
/* hook=1: route 0x8009EBC0 through librender's host-view wrapper, as the app
 * does (render_adapters.c rdl_scenery_cull_hook); 4:3 host view = ROM call */
extern int (*rdl_scenery_cull_hook)(int vp, const float eye[3], int rom_force_all);
int rdl_host_scenery_cull_rom(int vp, const float eye[3], int rom_force_all);

/* ---- bisection aids (dev): trace the C chain's dispatched calls, or run
 * chosen addresses as ROM code in mipsi from inside the C chain ---------- */
static uint32_t g_rom_addrs[512];
static int g_nrom;
static int g_trace;
static uint32_t g_log_addr;
static int ref_log_hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)u;
    printf("    REF %08X a0=%08X a1=%08X a2=%08X a3=%08X s0=%08X s2=%08X t0=%08X ra=%08X\n", addr, (uint32_t)c->r[4], (uint32_t)c->r[5],
           (uint32_t)c->r[6], (uint32_t)c->r[7], (uint32_t)c->r[16], (uint32_t)c->r[18], (uint32_t)c->r[8], (uint32_t)c->r[31]);
    if (getenv("LOGSTR")) { uint32_t p = (uint32_t)c->r[atoi(getenv("LOGSTR"))]; printf("      str:"); for (int i = 0; i < 16; i++) printf(" %02X", pp_ld_u8(p + (uint32_t)i)); printf("\n"); }
    return 0;
}
static uint32_t g_seen[4096];
static long g_seen_n[4096];
static int g_nseen;
static const PPPortInfo *const *g_saved_hand;
static PPPortInfo g_wrap[8192];
static const PPPortInfo *g_wrap_tab[8193];
static const PPPortInfo *g_wrap_orig[8192];
static int is_rom(uint32_t a)
{
    for (int i = 0; i < g_nrom; i++) if (g_rom_addrs[i] == a) return 1;
    return 0;
}
static PPRet run_rom(const PPPortInfo *p, const PPArg *a)
{
    MipsCpu c;
    mipsi_init(&c);
    int n = (int)strlen(p->sig), gi = 0, fi = 0;
    uint32_t sp = (pp_sp - 0x200u) & ~7u;
    c.r[29] = (uint64_t)(int64_t)(int32_t)sp;
    for (int i = 0; i < n; i++) {
        uint32_t v = a[i].v.i;
        if (p->sig[i] == 'f' && fi < 2 && gi == i) { c.f[12 + 2 * fi] = v; fi++; gi++; continue; }
        if (gi < 4) c.r[4 + gi] = (uint64_t)(int64_t)(int32_t)v;
        else pp_st_u32(sp + 4u * (uint32_t)gi, v);
        gi++;
    }
    PPRet r;
    memset(&r, 0, sizeof r);
    if (mipsi_call(&c, p->addr, 400000000ull) != 0) pp_fault(c.fault_msg, p->addr);
    r.i = (uint32_t)c.r[2];
    r.i2 = (uint32_t)c.r[3];
    r.f = 0;
    memcpy(&r.f, &c.f[0], 4);
    return r;
}
static PPRet wrap_fn(const PPArg *a)
{
    const PPPortInfo *me = pp_cur_port;
    int k = (int)(me - g_wrap);
    if (me < g_wrap || me >= g_wrap + 8192) {   /* called through another wrapper (rdl_live's view hook) */
        for (k = 0; k < 8192 && g_wrap_tab[k]; k++) if (g_wrap[k].addr == me->addr) break;
    }
    const PPPortInfo *orig = g_wrap_orig[k];
    if (g_trace) {
        int j = 0;
        while (j < g_nseen && g_seen[j] != orig->addr) j++;
        if (j == g_nseen && g_nseen < 4096) { g_seen[g_nseen] = orig->addr; g_seen_n[g_nseen++] = 0; }
        if (j < 4096) g_seen_n[j]++;
    }
    if (orig->addr == g_log_addr) {
        printf("    C   %08X", orig->addr);
        for (int i = 0; i < (int)strlen(orig->sig) && i < 8; i++) printf(" %08X", a[i].v.i);
        printf("\n");
        if (getenv("LOGSTR")) { uint32_t p = a[getenv("LOGSTRC") ? atoi(getenv("LOGSTRC")) : 0].v.i; printf("      str:"); for (int i = 0; i < 16; i++) printf(" %02X", pp_ld_u8(p + (uint32_t)i)); printf("\n"); }
    }
    if (is_rom(orig->addr)) return run_rom(orig, a);
    return orig->fn(a);
}
static void wrap_install(void)
{
    if (!g_trace && !g_nrom) return;
    g_saved_hand = pp_hand_table;
    int n = 0;
    for (int i = 0; i < pp_registry_count && n < 8192; i++) {
        const PPPortInfo *o = pp_lookup(pp_registry[i]->addr);
        g_wrap_orig[n] = o; g_wrap[n] = *o; g_wrap[n].fn = wrap_fn; g_wrap_tab[n] = &g_wrap[n]; n++;
    }
    for (int i = 0; g_saved_hand && g_saved_hand[i] && n < 8192; i++) {
        if (pp_lookup_generated(g_saved_hand[i]->addr)) continue;
        const PPPortInfo *o = g_saved_hand[i];
        g_wrap_orig[n] = o; g_wrap[n] = *o; g_wrap[n].fn = wrap_fn; g_wrap_tab[n] = &g_wrap[n]; n++;
    }
    g_wrap_tab[n] = NULL;
    pp_hand_table = g_wrap_tab;
}
static void wrap_remove(void) { if (g_trace || g_nrom) pp_hand_table = g_saved_hand; }

typedef struct {
    long diff, dl, d2, pool, task, other;
    uint32_t first_other;
} Diff;

static void region_diff(const uint8_t *ref, const uint8_t *c, const uint8_t *s, Diff *d)
{
    memset(d, 0, sizeof *d);
    int t = s[A_FRAMEIDX & 0x7FFFFF] & 1;
    uint32_t base = be32(s, A_TASKREC + (uint32_t)t * 128u + 88u);
    uint32_t dl = base + 40128u, task = A_TASKREC + (uint32_t)t * 128u;
    for (uint32_t p = 0; p < GC_RDRAM_SIZE; p++) {
        if (ref[p] == c[p]) continue;
        d->diff++;
        uint32_t a = 0x80000000u | p;
        if (a >= dl && a < dl + 0x8000u) d->dl++;
        else if (a >= A_GFX2BASE && a < A_GFX2BASE + 2 * 19200u) d->d2++;
        else if (a >= base && a < dl) d->pool++;
        else if (a >= task && a < task + 128u) d->task++;
        else { if (!d->other) d->first_other = a; d->other++; }
    }
}

/* one function, ROM vs production C, whole 8 MB compared */
static int run_call(uint8_t *s, const char *label, int xfail)
{
    /* o32 slots */
    uint32_t slot[32]; int ns = 0;
    PPArg pa[16]; char sig[17];
    for (int i = 0; i < g_ncargs && i < 16; i++) {
        if (g_cargs[i].k == 'd' || g_cargs[i].k == 'l') {
            ns = (ns + 1) & ~1;
            slot[ns++] = (uint32_t)(g_cargs[i].v >> 32); slot[ns++] = (uint32_t)g_cargs[i].v;
            double d; uint64_t u = g_cargs[i].v; memcpy(&d, &u, 8);
            pa[i] = g_cargs[i].k == 'd' ? pp_ad(d) : pp_al(u); sig[i] = g_cargs[i].k;
        } else { slot[ns++] = (uint32_t)g_cargs[i].v; pa[i] = pp_ai((uint32_t)g_cargs[i].v); sig[i] = 'i'; }
    }
    sig[g_ncargs] = 0;
    /* REF */
    memcpy(mipsi_mem, s, GC_RDRAM_SIZE);
    memset(mipsi_mem + GC_RDRAM_SIZE, 0xA5, PP_SCRATCH_SIZE);   /* stacks start dirty: an unwritten local cannot pass */
    mipsi_clear_hooks();
    for (size_t i = 0; i < sizeof k_ref_hooks / sizeof k_ref_hooks[0]; i++) mipsi_set_hook(k_ref_hooks[i], ref_shim_hook, NULL);
    MipsCpu c;
    mipsi_init(&c);
    uint32_t sp = (PP_STACK_TOP - 0x400u) & ~7u;
    c.r[29] = (uint64_t)(int64_t)(int32_t)sp;
    for (int k = 0; k < ns; k++) {
        if (k < 4) c.r[4 + k] = (uint64_t)(int64_t)(int32_t)slot[k];
        pp_st_u32(sp + 4u * (uint32_t)k, slot[k]);   /* home + outgoing area as an IDO caller leaves it */
    }
    int rfault = mipsi_call(&c, g_call, 100000000ull) != 0;
    if (rfault) printf("  REF fault: %s\n", c.fault_msg);
    uint8_t *ref = malloc(GC_RDRAM_SIZE);
    memcpy(ref, mipsi_mem, GC_RDRAM_SIZE);
    /* C */
    memcpy(mipsi_mem, s, GC_RDRAM_SIZE);
    memset(mipsi_mem + GC_RDRAM_SIZE, 0xA5, PP_SCRATCH_SIZE);
    pp_sp = PP_STACK_TOP;
    pp_stub_stats_reset();
    jmp_buf jb, *saved = pp_fault_jmp; int cfault = 0;
    pp_fault_jmp = &jb;
    if (setjmp(jb) == 0) pp_call(g_call, sig, "call", g_ncargs, pa);
    else { cfault = 1; pp_port_reset(); printf("  C fault: %s\n", pp_fault_msg); }
    pp_fault_jmp = saved;
    long diff = 0; uint32_t first = 0;
    for (uint32_t p = 0; p < GC_RDRAM_SIZE; p++) if (ref[p] != mipsi_mem[p]) { if (!diff) first = 0x80000000u | p; diff++; }
    int ok = !rfault && !cfault && diff == 0;
    int verdict = xfail ? !ok : ok;
    if (!g_quiet || !verdict) {
        printf("%s %s: call %08X(%s) REF %llu instr; diff %ld bytes", ok ? "PASS" : (xfail ? "XFAIL" : "FAIL"), label, g_call, sig,
               (unsigned long long)c.icount, diff);
        if (diff) printf(" first %08X", first);
        printf("\n");
        if (g_verbose && diff) {
            int shown = 0;
            for (uint32_t p = 0; p < GC_RDRAM_SIZE && shown < 16; p += 4)
                if (memcmp(ref + p, mipsi_mem + p, 4)) { printf("      %08X: ref %08X c %08X\n", 0x80000000u | p, be32(ref, p), be32(mipsi_mem, p)); shown++; }
        }
    }
    free(ref);
    free(s);
    return verdict ? 0 : 1;
}

static int run_case(const char *dump, const Poke *pk, int npk, unsigned steps, const char *label, int xfail)
{
    uint8_t *s = load_dump(dump);
    if (!s) { printf("SKIP %s: dump missing\n", label); return 0; }
    /* undo the frame's own toggles: newest complete task + its 2D buffer */
    uint32_t cur = be32(s, A_GFXP);
    int t = -1;
    for (int k = 0; k < 2; k++) {
        uint32_t rec = A_TASKREC + (uint32_t)k * 128u + 16u;
        if (be32(s, rec + 48) + be32(s, rec + 52) == cur) t = k;
    }
    if (t < 0) t = s[A_FRAMEIDX & 0x7FFFFF] & 1;   /* mid-frame dump: build into the current one */
    else {
        uint32_t rec = A_TASKREC + (uint32_t)t * 128u + 16u;
        uint32_t dl = be32(s, rec + 48), ds = be32(s, rec + 52);
        uint32_t d2 = (ds >= 24 && (be32(s, dl + ds - 24) >> 24) == 0xDE) ? be32(s, dl + ds - 20) : A_GFX2BASE;
        int u = (int)((d2 - A_GFX2BASE) / 19200u) & 1;
        uint32_t v = (uint32_t)(u ^ 1);
        s[A_GFX2IDX & 0x7FFFFF] = 0; s[(A_GFX2IDX & 0x7FFFFF) + 1] = 0; s[(A_GFX2IDX & 0x7FFFFF) + 2] = 0;
        s[(A_GFX2IDX & 0x7FFFFF) + 3] = (uint8_t)v;
    }
    s[A_FRAMEIDX & 0x7FFFFF] = (uint8_t)t;
    memset(s + (A_GFX2P & 0x7FFFFF), 0, 4);
    for (int i = 0; i < npk; i++) {
        uint32_t p = pk[i].addr & 0x7FFFFFu;
        for (uint32_t k = 0; k < pk[i].size; k++) s[p + k] = (uint8_t)(pk[i].val >> (8 * (pk[i].size - 1 - k)));
    }
    for (int i = 0; i < g_nstr; i++) {
        uint32_t p = g_str[i].addr & 0x7FFFFFu;
        size_t L = strlen(g_str[i].text);
        for (size_t k = 0; k <= L; k++) s[p + k] = (uint8_t)(g_str[i].text[k] == '_' ? ' ' : g_str[i].text[k]);
    }
    if (g_call) return run_call(s, label, xfail);

    /* ---- REF ---- */
    memcpy(mipsi_mem, s, GC_RDRAM_SIZE);
    memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
    mipsi_clear_hooks();
    for (size_t i = 0; i < sizeof k_ref_hooks / sizeof k_ref_hooks[0]; i++) mipsi_set_hook(k_ref_hooks[i], ref_shim_hook, NULL);
    if (g_log_addr) mipsi_set_hook(g_log_addr, ref_log_hook, NULL);
    g_ref_shim_calls = 0;
    pp_shim_reset_counters();
    MipsCpu c;
    int rfault = 0;
    uint64_t icount = 0;
    const uint32_t roots[4] = { 0x800EDDC0u, 0x800B811Cu, 0x800A04C4u, 0x800EDACCu };
    const unsigned rmask[4] = { RDL_LIVE_BEGIN, RDL_LIVE_DRAW, RDL_LIVE_DRAW, RDL_LIVE_END };
    for (int i = 0; i < 4 && !rfault; i++) {
        if (!(steps & rmask[i])) continue;
        mipsi_init(&c);
        c.r[4] = 0;
        if (mipsi_call(&c, roots[i], 400000000ull) != 0) {
            rfault = 1;
            printf("  REF fault in %08X: %s\n", roots[i], c.fault_msg);
        }
        icount += c.icount;
    }
    uint8_t *ref = malloc(GC_RDRAM_SIZE);
    memcpy(ref, mipsi_mem, GC_RDRAM_SIZE);

    /* ---- C (production dispatch) ---- */
    memcpy(mipsi_mem, s, GC_RDRAM_SIZE);
    memset(mipsi_mem + GC_RDRAM_SIZE, 0, PP_SCRATCH_SIZE);
    pp_sp = PP_STACK_TOP;
    RdlLiveFrame f;
    wrap_install();
    rdl_live_build(steps, &f);
    wrap_remove();
    if (g_trace)
        for (int i = 0; i < g_nseen; i++) {
            const PPPortInfo *o = pp_lookup(g_seen[i]);
            printf("    called %08X x%ld %s (%c)\n", g_seen[i], g_seen_n[i], o ? o->name : "?", o ? o->origin : '?');
        }

    if (getenv("DUMP2D")) {   /* dev: both 2D lists side by side from the 2D buffer this frame used */
        uint32_t b2 = A_GFX2BASE + (uint32_t)(be32(mipsi_mem, A_GFX2IDX) & 1) * 19200u;
        int n = atoi(getenv("DUMP2D"));
        for (int i = 0; i < (n > 0 ? n : 64); i++) {
            uint32_t q = b2 + 8u * (uint32_t)i;
            printf("    2d[%3d] %08X ref %08X %08X  c %08X %08X%s\n", i, q, be32(ref, q), be32(ref, q + 4), be32(mipsi_mem, q),
                   be32(mipsi_mem, q + 4), memcmp(ref + (q & 0x7FFFFF), mipsi_mem + (q & 0x7FFFFF), 8) ? "  <>" : "");
        }
    }
    Diff d;
    region_diff(ref, mipsi_mem, s, &d);
    int ok = !rfault && !f.fault && d.diff == 0;
    int verdict_ok = xfail ? !ok : ok;
    if (!g_quiet || !verdict_ok) {
        printf("%s %s: REF %llu instr, %ld shim calls; C stubs %ld%s; diff %ld bytes (main DL %ld, 2D %ld, pool %ld, OSTask %ld, other %ld%s",
               ok ? "PASS" : (xfail ? "XFAIL" : "FAIL"), label, (unsigned long long)icount, g_ref_shim_calls, f.stub_calls,
               f.fault ? ", C FAULT" : "", d.diff, d.dl, d.d2, d.pool, d.task, d.other, d.other ? "" : ")");
        if (d.other) printf(" first %08X)", d.first_other);
        printf("\n");
        for (int i = 0; i < f.nstubs && (g_verbose || !ok); i++) printf("    C stub %08X x%ld\n", f.stub_addr[i], f.stub_count[i]);
        if (f.fault) printf("    C fault: %s\n", f.fault_msg);
        if (g_verbose && d.diff) {
            int shown = 0;
            for (uint32_t p = 0; p < GC_RDRAM_SIZE && shown < 16; p += 4) {
                if (memcmp(ref + p, mipsi_mem + p, 4)) {
                    printf("      %08X: ref %08X c %08X (start %08X)\n", 0x80000000u | p, be32(ref, p), be32(mipsi_mem, p), be32(s, p));
                    shown++;
                }
            }
        }
    }
    free(ref);
    free(s);
    return verdict_ok ? 0 : 1;
}

static int parse_line(char *line, int *fails, int *n)
{
    char *tok[32];
    int nt = 0;
    for (char *t = strtok(line, " \t\r\n"); t && nt < 32; t = strtok(NULL, " \t\r\n")) {
        if (t[0] == '#') break;
        tok[nt++] = t;
    }
    if (!nt) return 0;
    char path[1024];
    const char *root = getenv("ROOT");
    if (!strncmp(tok[0], "${ROOT}", 7)) snprintf(path, sizeof path, "%s%s", root ? root : ".", tok[0] + 7);
    else snprintf(path, sizeof path, "%s", tok[0]);
    Poke pk[32];
    int npk = 0, xfail = 0;
    g_nstr = 0; g_call = 0; g_ncargs = 0; rdl_scenery_cull_hook = NULL;
    unsigned steps = RDL_LIVE_ALL;
    const char *label = NULL;
    for (int i = 1; i < nt; i++) {
        if (!strncmp(tok[i], "poke=", 5)) {
            char *q = tok[i] + 5, *sv = NULL;
            for (char *p = strtok_r(q, ",", &sv); p && npk < 32; p = strtok_r(NULL, ",", &sv)) {
                unsigned a, z, v;
                if (sscanf(p, "%x:%u:%x", &a, &z, &v) == 3 && z >= 1 && z <= 4) pk[npk++] = (Poke){ a, z, v };
            }
        } else if (!strncmp(tok[i], "steps=", 6)) {
            steps = 0;
            for (const char *p = tok[i] + 6; *p; p++)
                steps |= *p == 'b' ? RDL_LIVE_BEGIN : *p == 'd' ? RDL_LIVE_DRAW : *p == 'e' ? RDL_LIVE_END : 0;
        } else if (!strncmp(tok[i], "str=", 4) && g_nstr < 8) {
            unsigned a; char t[128];
            if (sscanf(tok[i] + 4, "%x:%127s", &a, t) == 2) { g_str[g_nstr].addr = a; snprintf(g_str[g_nstr].text, 128, "%s", t); g_nstr++; }
        } else if (!strcmp(tok[i], "hook=1")) rdl_scenery_cull_hook = rdl_host_scenery_cull_rom;
        else if (!strncmp(tok[i], "call=", 5)) g_call = (uint32_t)strtoul(tok[i] + 5, 0, 16);
        else if (!strncmp(tok[i], "args=", 5)) {
            char *q = tok[i] + 5, *sv = NULL;
            for (char *p = strtok_r(q, ",", &sv); p && g_ncargs < 12; p = strtok_r(NULL, ",", &sv))
                if (p[1] == ':') { g_cargs[g_ncargs].k = p[0]; g_cargs[g_ncargs].v = strtoull(p + 2, 0, 16); g_ncargs++; }
        } else if (!strncmp(tok[i], "name=", 5)) label = tok[i] + 5;
        else if (!strcmp(tok[i], "xfail")) xfail = 1;
    }
    char lab[256];
    if (!label) {
        const char *b = strrchr(path, '/');
        snprintf(lab, sizeof lab, "%s%s", b ? b + 1 : path, npk ? "+poke" : "");
        label = lab;
    }
    (*n)++;
    *fails += run_case(path, pk, npk, steps, label, xfail);
    return 1;
}

int main(int argc, char **argv)
{
    const char *in = NULL;
    char extra[1024] = "";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "--trace")) g_trace = 1;
        else if (!strncmp(argv[i], "--log=", 6)) { g_log_addr = (uint32_t)strtoul(argv[i] + 6, 0, 16); g_trace = 1; }
        else if (!strncmp(argv[i], "--rom=", 6)) {
            char *q = argv[i] + 6, *sv = NULL;
            for (char *t = strtok_r(q, ",", &sv); t && g_nrom < 512; t = strtok_r(NULL, ",", &sv)) g_rom_addrs[g_nrom++] = (uint32_t)strtoul(t, 0, 16);
        }
        else if (!strcmp(argv[i], "-q")) g_quiet = 1;
        else if (!in) in = argv[i];
        else { strncat(extra, " ", sizeof extra - strlen(extra) - 1); strncat(extra, argv[i], sizeof extra - strlen(extra) - 1); }
    }
    if (!in) { fprintf(stderr, "usage: rdl_frame_oracle CASEFILE|DUMP [poke=..] [steps=..] [-v] [-q]\n"); return 2; }
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    gc_rdram = mipsi_mem;                 /* one memory: ROM code, C ports, shims */
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_rt_init();
    /* the vararg text ports are installed by their users (rdl_hud.c header) */
    pp_hand_add_list(rdl_hud_vararg_ports());
    int fails = 0, n = 0;
    size_t L = strlen(in);
    if (L > 4 && !strcmp(in + L - 4, ".txt")) {
        FILE *f = fopen(in, "r");
        if (!f) { perror(in); return 2; }
        char line[2048];
        while (fgets(line, sizeof line, f)) parse_line(line, &fails, &n);
        fclose(f);
    } else {
        char line[2048];
        snprintf(line, sizeof line, "%s%s", in, extra);
        parse_line(line, &fails, &n);
    }
    printf("%s rdl_frame_oracle: %d/%d cases as expected\n", fails ? "FAIL" : "PASS", n - fails, n);
    return fails ? 1 : 0;
}
