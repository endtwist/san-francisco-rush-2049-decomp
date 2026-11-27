/*
 * hw_voices_free — MusyX hardware layer: frees the two frame command
 * buffers, the voice records and the work area through the free hook.
 *
 * ROM: 0x8001144C (116 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h); the voice block is hw.voice_block (the first voice record of its block).
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx.h"


void hw_voices_free(void)
{
    AudioState *voices = hw.voice_block;

    /* the original leaves the words naming the freed blocks (mx_free_records: their first arena bytes) */
    hw.sfd_buffer0 = (AudioBlock *)mx_free_records(hw.sfd_buffer0);
    hw.sfd_buffer1 = (AudioBlock *)mx_free_records(hw.sfd_buffer1);
    hw.voice_block = (AudioState *)mx_free_records(voices);   /* the voice records' block: hw.voice_block names its first byte */
    if (hw.voice_slots == voices)
        hw.voice_slots = hw.voice_block;
    hw.work_buffer = (u8 *)mx_free_records(hw.work_buffer);
}
