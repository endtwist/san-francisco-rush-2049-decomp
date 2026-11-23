/*
 * hw_delay_exit — MusyX hardware layer: releases the active delay, then
 * frees the delay buffer if there is one.
 *
 * ROM: 0x800110C4 (64 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h).
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
void pp_hw_delay_release(void);

void pp_hw_delay_exit(void);

void pp_hw_delay_exit(void)
{
    pp_hw_delay_release();
    if (hw.delay_buffer != 0) {
        mx_free_word(hw.delay_buffer);
    }
}
