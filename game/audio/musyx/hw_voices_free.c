/*
 * hw_voices_free — MusyX hardware layer: frees the two frame command
 * buffers, the voice records and the work area through the free hook.
 *
 * ROM: 0x8001144C (116 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h); the voice block is a typed pointer, the other words hold block addresses.
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hw_voices_free(void);
extern u32 hw_voice_heap_block;   /* hw_voices_alloc.c */

void pp_hw_voices_free(void)
{
    mx_free_word(hw.sfd_buffer0);
    mx_free_word(hw.sfd_buffer1);
    mx_free_word(hw_voice_heap_block);
    mx_free_word(hw.work_buffer);
}
