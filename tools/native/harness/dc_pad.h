/*
 * dc_pad.h -- the controllers of a case for the harness (dc-pre: dc_pad_from_case();).
 *
 * osContInit (boot/boot_libultra.c) asks the PIF which controllers answer; the native PIF model (boot/boot_os.c pif_run) has all four unless the host's pad
 * hook says otherwise. The set a case was recorded with is the bitpattern osContInit left (the byte at 0x80111950, the case's exit word): the pad hook
 * reports those channels present and no others, so the native PIF answers as the reference's did (DC_PAD_MASK of the seed generator, dc_main.c).
 * A read whose answer the recording holds (an SI answer event, or the PIF words of the running callee) takes that block: the Controller Pak status is
 * the recording's, which the PIF model does not know.
 */
#ifndef DC_PAD_H
#define DC_PAD_H
#include "boot/boot.h"

int dc_case_exit_word(u32 n64, u32 *val);       /* dc_main.c */
int dc_si_answer(u8 *block);                    /* dc_main.c: the recorded block of this PIF read (an SI answer event), 0: none */

const u32 *dc_real_callee_words(u32 *n, u32 lo, u32 hi);           /* dc_main.c */
#define DC_PAD_PIF_BUF 0x00037AA0u                                  /* __osContPifRam, physical */

static u32 dc_pad_mask;
/* a PIF read: the block of the recording's SI answer event; in a recording without them, the PIF words the running callee changed (osContInit reads the
 * PIF inside its call: its recorded words hold the PIF's answer, the Controller Pak status of every channel); else the PIF model's answer (0) */
static int dc_pad_si_read(u8 *block)
{
    u32 n, hit = 0;
    const u32 *w;

    if (dc_si_answer(block)) return 1;
    w = dc_real_callee_words(&n, DC_PAD_PIF_BUF, DC_PAD_PIF_BUF + 64);
    for (u32 i = 0; w && i < n; i++) {
        u32 p = w[2 * i], v = w[2 * i + 1];
        if (p < DC_PAD_PIF_BUF || p >= DC_PAD_PIF_BUF + 64 || (p & 3)) continue;
        block[p - DC_PAD_PIF_BUF] = (u8)(v >> 24); block[p - DC_PAD_PIF_BUF + 1] = (u8)(v >> 16);
        block[p - DC_PAD_PIF_BUF + 2] = (u8)(v >> 8); block[p - DC_PAD_PIF_BUF + 3] = (u8)v;
        hit = 1;
    }
    if (hit) block[63] = 0;
    return (int)hit;
}
static void dc_pad_hook(void *user, int ch, u16 *buttons, s8 *x, s8 *y, int *present)
{
    (void)user; (void)buttons; (void)x; (void)y;
    *present = ch >= 0 && ch < 4 && ((dc_pad_mask >> ch) & 1u);
}

/* osContInit (0x80009450) of the ROM with __osContinitialized (0x8002C3B0) 0 always sets it, and with it set returns 0 at once: a call log whose osContInit
 * changed no word and returned 0 (a seed log of tools/native/targeted/b8_cases.py: the reference answers the callee from it) is a call made with the flag set.
 * The native osContInit runs for real and reads the flag (__osContPifBuf), so the case gets the word the original held (dc_seed_word: only when the case does
 * not hold it) */
#define DC_CONT_INIT 0x80009450u
#define DC_CONT_INITIALIZED 0x8002C3B0u
int dc_case_kid_touched(u32 addr, u32 n, u32 *nchg, u32 *nin);     /* dc_main.c */
int dc_case_kid_result(u32 addr, u32 n, u32 *ret);                  /* dc_main.c */
int dc_seed_word(u32 n64, u32 v);                                   /* dc_main.c */

static inline void dc_pad_from_case(void)
{
    static BootConfig cfg;
    u32 w, nchg, nin, ret;

    if (dc_case_kid_touched(DC_CONT_INIT, 0, &nchg, &nin) && nchg == 0 && dc_case_kid_result(DC_CONT_INIT, 0, &ret) && ret == 0)
        (void)dc_seed_word(DC_CONT_INITIALIZED, 1);
    if (!dc_case_exit_word(0x80111950u, &w))    /* bitpattern: a case that does not reach osContInit's answer keeps the PIF as it is */
        return;
    dc_pad_mask = w >> 24;
    memset(&cfg, 0, sizeof cfg);
    cfg.hooks.pad = dc_pad_hook;
    boot_os_config_set(&cfg);
    /* a read takes the block the recording's SI answer event holds; a read the recording has no answer for is the PIF model's (dc_native_prepare made a
     * PIF read keep the block, for a case whose switch event holds the answer) */
    boot_os_si_read_hook = dc_pad_si_read;
}
#endif
