/*
 * rdl_live — builds one frame's graphics task (begin, prep/draw, end) on the RDRAM mirror.
 *
 * rdl_live_build() calls the ROM frame functions in the order the two ROM
 * threads do and reports the main display list, the 2D/HUD list, the
 * OSTask address and the range emitted by the per-view scene call (that
 * call is wrapped while the build runs). A fault in a ported function
 * (bad N64 pointer) aborts the build and is reported in the result.
 * rdl_live_check() rebuilds the newest frame of a memory dump and compares
 * the bytes written with the ones in the dump.
 *
 * ROM: none (C helper)
 */
#include "rdl_live.h"
#include "../runtime/pp_rt.h"   /* ported runtime (also builds under game/Makefile: -I gamecore -I core) */

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

#define A_FRAMEIDX   0x8015F72Du   /* s8: frame buffer index (toggled by the frame end)   */
#define A_TASKREC    0x80156BE0u   /* 128-byte frame records; OSTask at +16, base at +88   */
#define A_GFXP       0x801497C8u   /* Gfx *: main display-list cursor                    */
#define A_GFX2P      0x80149438u   /* Gfx *: 2D/HUD list cursor (0 = closed)              */
#define A_GFX2IDX    0x8012E6C0u   /* s32: 2D list buffer index                           */
#define A_GFX2BASE   0x80124FE8u   /* 2 x 19200-byte 2D list buffers                      */
#define GFX2_SIZE    19200u
#define DL_OFFSET    40128u        /* main DL = frame base + 0x9CC0 (matrix pool below)   */
#define A_NVIEWS     0x80146204u
#define A_CAMS       0x80150B70u

#define F_BEGIN 0x800EDDC0u
#define F_PREP  0x800B811Cu   /* views' camera finalise + HUD/text into the 2D list */
#define F_DRAW  0x800A04C4u
#define F_END   0x800EDACCu
#define F_VIEW  0x8009F058u

/* The scene step is 0x800A04C4 itself; to report the per-view emission range
 * (rdl_emit_objmap) without re-implementing it, the per-view call is wrapped:
 * the first wrapped call records the cursor before, every call the cursor
 * after. The wrapper is installed only while rdl_live_build runs. */
static int g_view_calls;
static uint32_t g_emit_a, g_emit_b;
static const PPPortInfo *g_view_port;
static PPRet view_wrap(const PPArg *a)
{
    if (g_view_calls++ == 0) g_emit_a = pp_ld_u32(A_GFXP);
    PPRet r = g_view_port->fn(a);
    g_emit_b = pp_ld_u32(A_GFXP);
    return r;
}

static void collect_stubs(RdlLiveFrame *o)
{
    static u32 addr[256];
    static long cnt[256];
    static const char *lab[256];
    int n = pp_stub_frame_stats(addr, cnt, lab, 256);   /* this frame's window; totals stay cumulative */
    o->nstubs = 0;
    o->stub_calls = 0;
    for (int i = 0; i < n; i++) {
        o->stub_calls += cnt[i];
        if (o->nstubs < 16) { o->stub_addr[o->nstubs] = addr[i]; o->stub_count[o->nstubs] = cnt[i]; o->nstubs++; }
    }
}

int rdl_live_build(unsigned steps, RdlLiveFrame *o)
{
    memset(o, 0, sizeof *o);
    pp_rt_init();
    o->idx = pp_ld_s8(A_FRAMEIDX) & 1;
    o->task = A_TASKREC + (u32)o->idx * 128u + 16u;
    pp_stub_frame_mark();   /* per-frame window only: never resets the process totals */

    /* per-view wrapper: same address/signature as the dispatch target */
    const PPPortInfo *view = pp_lookup(F_VIEW);
    static PPPortInfo wrap;
    static const PPPortInfo *wrap_tab[2];
    const PPPortInfo *const *saved_hand = pp_hand_table;
    if (view) {
        g_view_port = view;
        wrap = *view;
        wrap.fn = view_wrap;
        wrap.origin = 'h';
    }
    g_view_calls = 0;
    g_emit_a = g_emit_b = 0;

    jmp_buf jb, *saved_jb = pp_fault_jmp;
    pp_fault_jmp = &jb;
    if (setjmp(jb) == 0) {
        if (steps & RDL_LIVE_BEGIN) {
            pp_call_v(F_BEGIN, "", "gfx_frame_begin", 0);
        }
        o->dl = pp_ld_u32(A_TASKREC + (u32)o->idx * 128u + 88u) + DL_OFFSET;
        o->dl2 = pp_ld_u32(A_GFX2P) ? A_GFX2BASE + (u32)pp_ld_s32(A_GFX2IDX) * GFX2_SIZE : 0;
        o->dl2_buf_end = o->dl2 ? o->dl2 + GFX2_SIZE : 0;
        if (steps & RDL_LIVE_DRAW) {
            if (view) {
                /* hand table = wrapper first, then the installed hand table:
                 * pp_lookup searches pp_hand_table linearly, first hit wins */
                static const PPPortInfo *merged[4096];
                int n = 0;
                merged[n++] = &wrap;
                for (int i = 0; saved_hand && saved_hand[i] && n < 4095; i++) merged[n++] = saved_hand[i];
                merged[n] = NULL;
                (void)wrap_tab;
                pp_hand_table = merged;
            }
            pp_call_v(F_PREP, "", "view_records_update", 0);
            pp_call_v(F_DRAW, "i", "ui_frame_draw", 1, pp_ai(0));
            pp_hand_table = saved_hand;
        }
        uint32_t c2 = pp_ld_u32(A_GFX2P);
        if (c2) o->dl2_end = c2;
        if (steps & RDL_LIVE_END) {
            pp_call_v(F_END, "", "frame_task_submit", 0);
            o->dl_end = pp_ld_u32(o->task + 48) + pp_ld_u32(o->task + 52);
        } else {
            o->dl_end = pp_ld_u32(A_GFXP);
        }
    } else {
        pp_hand_table = saved_hand;
        pp_port_reset();
        o->fault = 1;
        snprintf(o->fault_msg, sizeof o->fault_msg, "%s", pp_fault_msg);
    }
    pp_fault_jmp = saved_jb;
    o->emit_a = g_emit_a;
    o->emit_b = g_emit_b;
    collect_stubs(o);
    return o->fault ? -1 : 0;
}

/* ---------------------------------------------------------------- check -- */

static uint32_t dbe32(const uint8_t *r, uint32_t a)
{
    a &= 0x7FFFFFu;
    return ((uint32_t)r[a] << 24) | ((uint32_t)r[a + 1] << 16) | ((uint32_t)r[a + 2] << 8) | r[a + 3];
}

/* length of a DL from `a` up to and including its G_ENDDL (top level only) */
static int dl_len(const uint8_t *r, uint32_t a, int max)
{
    for (int i = 0; i < max; i++)
        if ((dbe32(r, a + 8u * (uint32_t)i) >> 24) == 0xDF) return i + 1;
    return max;
}

/* bytes a DL references inside [lo, hi): matrices, movemem blocks, vertices,
 * and inline sub-lists (followed). Calls fn(addr, len) per reference. */
typedef void (*ref_fn)(uint32_t a, uint32_t n, void *ctx);
static void dl_refs(const uint8_t *r, uint32_t a, int max, uint32_t lo, uint32_t hi, ref_fn fn, void *ctx, int depth)
{
    for (int i = 0; i < max; i++) {
        uint32_t w0 = dbe32(r, a + 8u * (uint32_t)i), w1 = dbe32(r, a + 8u * (uint32_t)i + 4);
        uint32_t op = w0 >> 24, n = 0;
        if (op == 0xDF) return;
        if (op == 0xDA) n = 64;
        else if (op == 0xDC) n = (((w0 >> 19) & 0x1F) + 1) * 8;
        else if (op == 0x01) n = ((w0 >> 12) & 0xFF) * 16;
        else if (op == 0xDE) {
            if (w1 >= lo && w1 < hi && depth < 8) dl_refs(r, w1, 4096, lo, hi, fn, ctx, depth + 1);
            if ((w0 >> 16 & 0xFF) == 1) return;   /* branch, no return */
            continue;
        }
        if (n && w1 >= lo && w1 < hi) fn(w1, n, ctx);
    }
}
typedef struct { const uint8_t *rom; long bytes, diff; int verbose; } RefCtx;
static void ref_cmp(uint32_t a, uint32_t n, void *c_)
{
    RefCtx *c = c_;
    for (uint32_t k = 0; k < n; k++) {
        uint32_t p = (a + k) & 0x7FFFFFu;
        c->bytes++;
        if (gc_rdram[p] != c->rom[p]) {
            if (c->verbose && c->diff < 8)
                fprintf(stderr, "  ref %08X+%u: ours %02X rom %02X\n", a, k, gc_rdram[p], c->rom[p]);
            c->diff++;
        }
    }
}

static int cmp_list(const uint8_t *rom, uint32_t a, int n_rom, int n_ours, int verbose, const char *what, int *first)
{
    int diff = 0, n = n_rom > n_ours ? n_rom : n_ours;
    *first = -1;
    for (int i = 0; i < n; i++) {
        uint32_t q = a + 8u * (uint32_t)i;
        uint32_t r0 = i < n_rom ? dbe32(rom, q) : 0, r1 = i < n_rom ? dbe32(rom, q + 4) : 0;
        uint32_t o0 = i < n_ours ? dbe32(gc_rdram, q) : 0, o1 = i < n_ours ? dbe32(gc_rdram, q + 4) : 0;
        if (r0 != o0 || r1 != o1) {
            if (*first < 0) *first = i;
            if (verbose && diff < 12)
                fprintf(stderr, "  %s[%d] %08X: ours %08X %08X  rom %08X %08X\n", what, i, q, o0, o1, r0, r1);
            diff++;
        }
    }
    return diff;
}

int rdl_live_check(const uint8_t *dump, int task, int verbose, RdlLiveReport *rep)
{
    memset(rep, 0, sizeof *rep);
    gc_rdram_init();
    pp_rt_init();
    memcpy(gc_rdram, dump, GC_RDRAM_SIZE);

    /* newest complete task: the record whose DL ends at the main cursor */
    uint32_t cur = dbe32(dump, A_GFXP);
    int t = task;
    if (t < 0)
        for (int k = 0; k < 2; k++) {
            uint32_t rec = A_TASKREC + (uint32_t)k * 128u + 16u;
            if (dbe32(dump, rec + 48) + dbe32(dump, rec + 52) == cur) t = k;
        }
    if (t < 0) { snprintf(rep->summary, sizeof rep->summary, "no complete task (cursor %08X mid-frame)", cur); return 2; }
    rep->task_idx = t;
    uint32_t rec = A_TASKREC + (uint32_t)t * 128u + 16u;
    uint32_t dl = dbe32(dump, rec + 48), ds = dbe32(dump, rec + 52);
    uint32_t base = dbe32(dump, A_TASKREC + (uint32_t)t * 128u + 88u);
    rep->dl_cmds_rom = (int)(ds / 8);
    /* 2D list used by this frame: the G_DL right before FULLSYNC/ENDDL */
    uint32_t d2 = 0;
    if (ds >= 24 && (dbe32(dump, dl + ds - 24) >> 24) == 0xDE) d2 = dbe32(dump, dl + ds - 20);
    int u = d2 ? (int)((d2 - A_GFX2BASE) / GFX2_SIZE) : 0;
    rep->dl2_cmds_rom = d2 ? dl_len(dump, d2, (GFX2_SIZE / 8)) : 0;

    /* pre-frame state the frame's own steps changed (begin toggles the 2D
     * index, end toggles the frame index) */
    pp_st_s8(A_FRAMEIDX, (s8)t);
    pp_st_s32(A_GFX2IDX, u ^ 1);
    pp_st_u32(A_GFX2P, 0);
    /* poison what the frame writes, so an unwritten byte cannot match */
    memset(gc_rdram + (base & 0x7FFFFFu), 0xA5, DL_OFFSET + ds + 64);
    memset(gc_rdram + (A_GFX2BASE & 0x7FFFFFu) + (uint32_t)u * GFX2_SIZE, 0xA5, GFX2_SIZE);
    for (int k = 0; k < 16; k++)          /* words the frame end writes */
        if (k != 5) pp_st_u32(rec + 4u * (uint32_t)k, 0xA5A5A5A5u);

    RdlLiveFrame f;
    rdl_live_build(RDL_LIVE_ALL, &f);
    rep->stub_calls = f.stub_calls;
    rep->fault = f.fault;
    if (verbose)
        for (int i = 0; i < f.nstubs; i++) fprintf(stderr, "  stub %08X x%ld\n", f.stub_addr[i], f.stub_count[i]);
    if (f.fault) fprintf(stderr, "  fault: %s\n", f.fault_msg);

    rep->dl_cmds = f.dl_end > f.dl ? (int)((f.dl_end - f.dl) / 8) : 0;
    rep->dl_diff = cmp_list(dump, dl, rep->dl_cmds_rom, rep->dl_cmds, verbose, "dl", &rep->dl_first_diff);
    if (d2) {
        rep->dl2_cmds = dl_len(gc_rdram, d2, (GFX2_SIZE / 8));
        rep->dl2_diff = cmp_list(dump, d2, rep->dl2_cmds_rom, rep->dl2_cmds, verbose, "2d", &rep->dl2_first_diff);
    }
    RefCtx rc = { dump, 0, 0, verbose };
    dl_refs(dump, dl, rep->dl_cmds_rom, base, base + DL_OFFSET + ds, ref_cmp, &rc, 0);
    if (d2) dl_refs(dump, d2, rep->dl2_cmds_rom, base, base + DL_OFFSET + ds, ref_cmp, &rc, 0);
    rep->ref_bytes = rc.bytes;
    rep->ref_diff = rc.diff;
    for (int k = 0; k < 16; k++) {
        if (k == 1) continue;   /* flags: RSP queue depth 0x80114730 */
        uint32_t a = rec + 4u * (uint32_t)k;
        if (dbe32(dump, a) != pp_ld_u32(a)) {
            if (verbose) fprintf(stderr, "  task word %d: ours %08X rom %08X\n", k, pp_ld_u32(a), dbe32(dump, a));
            rep->task_diff++;
        }
    }
    int ok = !f.fault && !rep->dl_diff && !rep->dl2_diff && !rep->ref_diff && !rep->task_diff;
    snprintf(rep->summary, sizeof rep->summary,
             "%s task %d: main DL %d/%d cmds, %d differ; 2D list %d/%d cmds, %d differ; referenced pool bytes %ld, %ld differ; "
             "OSTask %d words differ; stub calls %ld%s",
             ok ? "IDENTICAL" : "DIFFERENT", t, rep->dl_cmds, rep->dl_cmds_rom, rep->dl_diff, rep->dl2_cmds, rep->dl2_cmds_rom,
             rep->dl2_diff, rep->ref_bytes, rep->ref_diff, rep->task_diff, rep->stub_calls, f.fault ? ", FAULT" : "");
    return ok ? 0 : 1;
}
