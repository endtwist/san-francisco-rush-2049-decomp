/*
 * rdl_live_check -- validation of the frame builder (game/render/rdl_live.c) against a ROM dump.
 *
 * Loads the dump into the emulated memory, runs rdl_live_build over it and compares the bytes the build writes (main DL, 2D list, matrix pool, OSTask) with
 * the ones the ROM wrote in the dump. It needs the state to be loaded from the image (the harness' state module); it is a tool, not part of the game library.
 */
#include "rdl_live.h"
#include "rdl_live_check.h"
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define A_GFXP       0x801497C8u   /* Gfx *: main display-list cursor                    */
#define A_TASKREC    0x80156BE0u   /* 128-byte frame records; OSTask at +16, base at +88   */
#define A_GFX2BASE   0x80124FE8u   /* 2 x 19200-byte 2D list buffers                      */
#define GFX2_SIZE    19200u
#define DL_OFFSET    40128u        /* main DL = frame base + 0x9CC0 (matrix pool below)   */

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
    ST(frameidx, (s8)t);
    ST(steady_cam_pos, 4, x, u ^ 1);
    ST(gfx2p, 0);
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
