/*
 * dc_pad.h -- the controllers of a case for the harness (dc-pre: dc_pad_from_case();).
 *
 * osContInit (boot/boot_libultra.c) asks the PIF which controllers answer; the native PIF model (boot/boot_os.c pif_run) has all four unless the host's pad
 * hook says otherwise. The set a case was recorded with is the bitpattern osContInit left (the byte at 0x80111950, the case's exit word): the pad hook
 * reports those channels present and no others, so the native PIF answers as the reference's did (DC_PAD_MASK of the seed generator, dc_main.c).
 */
#ifndef DC_PAD_H
#define DC_PAD_H
#include "boot/boot.h"

int dc_case_exit_word(u32 n64, u32 *val);       /* dc_main.c */
int dc_si_answer(u8 *block);                    /* dc_main.c: the recorded block of this PIF read (an SI answer event), 0: none */

static u32 dc_pad_mask;
static void dc_pad_hook(void *user, int ch, u16 *buttons, s8 *x, s8 *y, int *present)
{
    (void)user; (void)buttons; (void)x; (void)y;
    *present = ch >= 0 && ch < 4 && ((dc_pad_mask >> ch) & 1u);
}

static inline void dc_pad_from_case(void)
{
    static BootConfig cfg;
    u32 w;

    if (!dc_case_exit_word(0x80111950u, &w))    /* bitpattern: a case that does not reach osContInit's answer keeps the PIF as it is */
        return;
    dc_pad_mask = w >> 24;
    memset(&cfg, 0, sizeof cfg);
    cfg.hooks.pad = dc_pad_hook;
    boot_os_config_set(&cfg);
    /* a read takes the block the recording's SI answer event holds; a read the recording has no answer for is the PIF model's (dc_native_prepare made a
     * PIF read keep the block, for a case whose switch event holds the answer) */
    boot_os_si_read_hook = dc_si_answer;
}
#endif
