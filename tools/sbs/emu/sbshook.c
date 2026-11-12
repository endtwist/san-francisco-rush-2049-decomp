/* sbshook.c — side-by-side (sbs) hooks for a PRIVATE copy of harness/m64core-dbg (docs/081).
 * Compiled INTO the core by tools/sbs/emu/patch_sbs.py. DEVELOPMENT ONLY.
 *
 *  - sbs_hit(): called from DECLARE_JUMP of the interpreters on every taken jump (same hook
 *    point as the cov10 counter, docs/079). A JAL to the address set with sbs_set_call_cb()
 *    calls the frontend's callback BEFORE the callee's first instruction (the game thread's
 *    `jal game_loop` 0x80002514 has a nop delay slot, so the callback sees the RDRAM exactly
 *    as the callee will).
 *  - sbs_write(): called from r4300_write_aligned_word / _dword (every CPU store: SB/SH/SW/
 *    SWL/SWR/SD/SWC1/SDC1...) with the PHYSICAL address before the store. While a watch range
 *    is set (sbs_watch()), every store that hits it is logged:
 *      W frame=<f> pc=<pc of the store> ra=<$ra> addr=<phys|0x80000000> old=<word> new=<word> mask=<mask>
 *    RCP DMA writes (SI / PI / SP) do not pass here (a watched change with no W line = DMA).
 * Exported for the frontend (dlsym): sbs_set_call_cb, sbs_watch, sbs_set_frame. */
#include <stdint.h>
#include <stdio.h>
#include "device/r4300/r4300_core.h"
#include "device/rdram/rdram.h"
#include "device/r4300/cp0.h"
#include "device/r4300/interrupt.h"

typedef void (*sbs_call_fn)(uint32_t target, uint32_t pc);   /* pc = the JAL's address */
static sbs_call_fn g_cb;
static uint32_t g_cb_target[64]; static int g_ncb;
static uint32_t g_w_lo, g_w_hi, g_frame;
static FILE *g_w_log;

/* add a target: every JAL to it calls cb(target) before the callee runs (up to 64 targets) */
__attribute__((visibility("default"))) void sbs_set_call_cb(uint32_t target, sbs_call_fn cb) { if (g_ncb < 64) g_cb_target[g_ncb++] = target; g_cb = cb; }
__attribute__((visibility("default"))) void sbs_set_frame(uint32_t f) { g_frame = f; }
/* VI interrupts since power-on (new_vi of main.c; the frontend's frame callback counts gfx tasks) */
__attribute__((visibility("default"))) volatile uint32_t sbs_vi_count;
void sbs_vi(void) { sbs_vi_count++; }
/* lo/hi: KSEG0 addresses [lo, hi); log NULL = off */
__attribute__((visibility("default"))) void sbs_watch(uint32_t lo, uint32_t hi, FILE *log)
{
    g_w_lo = lo & 0x1FFFFFFFu; g_w_hi = hi & 0x1FFFFFFFu; g_w_log = log;
}

/* call log (sbs_calllog): every JAL to one of the targets logs
 *   C <target> a0 a1 a2 a3 sp ra [sp+0x10] [sp+0x14] thread=<__osRunningThread>
 * vi=<VI interrupts so far> (OS object creation for tools/sbs/gen_expected.py; the VI for timing studies). Stack depth: per running thread
 * (__osRunningThread 0x8002C3E0) the lowest $sp seen at any call -> sbs_stackdump(). */
static uint32_t g_log_t[32]; static int g_nlog; static FILE *g_clog;
static uint32_t g_st_thr[64], g_st_min[64]; static int g_nst;
__attribute__((visibility("default"))) void sbs_calllog(FILE *f, const uint32_t *targets, int n)
{
    g_clog = f; g_nlog = n > 32 ? 32 : n;
    for (int i = 0; i < g_nlog; i++) g_log_t[i] = targets[i];
}
__attribute__((visibility("default"))) void sbs_stackdump(FILE *f)
{
    for (int i = 0; i < g_nst; i++) fprintf(f, "S thread=%08X min_sp=%08X\n", g_st_thr[i], g_st_min[i]);
}
static uint32_t rdw(struct r4300_core *r4300, uint32_t a)
{
    a &= 0x1FFFFFFCu;
    if (!r4300->rdram || !r4300->rdram->dram || a >= r4300->rdram->dram_size) return 0;
    return r4300->rdram->dram[a >> 2];
}

static struct r4300_core *g_r4300;
/* COUNT now and the COUNT of the next VI interrupt (where in the VI field the CPU is; docs/089 sec. 3) */
__attribute__((visibility("default"))) void sbs_now(uint32_t *cnt, uint32_t *nvi)
{
    *cnt = *nvi = 0;
    if (!g_r4300) return;
    cp0_update_count(g_r4300);
    *cnt = r4300_cp0_regs(&g_r4300->cp0)[CP0_COUNT_REG];
    unsigned int *ev = get_event(&g_r4300->cp0.q, VI_INT);
    *nvi = ev ? *ev : 0;
}
void sbs_hit(struct r4300_core *r4300, uint32_t target, int is_call)
{
    if (is_call != 1) return;
    g_r4300 = r4300;
    if (g_cb) for (int i = 0; i < g_ncb; i++) if (target == g_cb_target[i]) { g_cb(target, *r4300_pc(r4300)); break; }
    if (!g_clog) return;
    int64_t *r = r4300_regs(r4300);
    uint32_t sp = (uint32_t)r[29], thr = rdw(r4300, 0x8002C3E0u);
    int k = 0;
    for (; k < g_nst; k++) if (g_st_thr[k] == thr) break;
    if (k == g_nst && g_nst < 64) { g_st_thr[k] = thr; g_st_min[k] = sp; g_nst++; }
    else if (k < g_nst && sp < g_st_min[k] && (sp & 0xFF000000u) == 0x80000000u) g_st_min[k] = sp;
    for (int i = 0; i < g_nlog; i++)
        if (g_log_t[i] == target) {
            uint32_t cnt, nvi; sbs_now(&cnt, &nvi);   /* where in the VI field (docs/089 sec. 3) */
            fprintf(g_clog, "C %08X %08X %08X %08X %08X sp=%08X ra=%08X s10=%08X s14=%08X thread=%08X vi=%u cnt=%u nvi=%u\n", target,
                    (uint32_t)r[4], (uint32_t)r[5], (uint32_t)r[6], (uint32_t)r[7], sp, (uint32_t)r[31],
                    rdw(r4300, sp + 0x10), rdw(r4300, sp + 0x14), thr, sbs_vi_count, cnt, nvi);
            break;
        }
}

void sbs_write(struct r4300_core *r4300, uint32_t paddr, uint32_t value, uint32_t mask)
{
    if (!g_w_log) return;
    paddr &= 0x1FFFFFFCu;
    if (paddr + 4 <= g_w_lo || paddr >= g_w_hi) return;
    uint32_t old = 0;
    if (r4300->rdram && r4300->rdram->dram && paddr < r4300->rdram->dram_size) old = r4300->rdram->dram[paddr >> 2];
    uint32_t nw = (old & ~mask) | (value & mask);
    uint32_t pc = *r4300_pc(r4300) - 4;
    uint32_t ra = (uint32_t)r4300_regs(r4300)[31];
    fprintf(g_w_log, "W frame=%u pc=%08X ra=%08X addr=%08X old=%08X new=%08X mask=%08X%s\n", g_frame, pc, ra,
            paddr | 0x80000000u, old, nw, mask, old == nw ? " same" : "");
}
