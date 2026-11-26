/*
 * hw_task_submit — MusyX hardware layer: sends the frame's commands to the
 * mixer.
 *
 * If `count` is not 0, hands the `count` command blocks at
 * `commands` (the records of the buffer, gathered into one run) to the submit hook (snd_hook_0, which the sound hook table always sets to audio_task_submit: the AudioTask goes to the host mixer
 * and its reply to the audio reply queue; the RSP microcode task, its boot / code / data sections and the cache write-back of the original have
 * no native counterpart) and sets the task-pending flag hw.task_pending, which hw_task_wait answers by receiving that reply.
 *
 * ROM: 0x80011910 (208 bytes)
 */
#include "native/types.h"
#include "native/nat_platform.h"
#include "musyx_native.h"
#include "musyx.h"

void pp_audio_task_submit(const AudioTask *task);
AudioBlock *hw_command_block(u32 k);   /* hw_subframe_build.c: block k of the current command buffer (hw.sfd_current is block 0) */

/* The blocks of a command buffer are records of their own (2576 bytes apart in the buffer: hw_subframe_build makes block k at the address of
 * block 0 plus k * 2576), not a host array, while the AudioTask names a run of `blocks` AudioBlocks: the frame's blocks are handed on as one. */
#define HW_TASK_MAX_BLOCKS 16
static AudioBlock task_blocks[HW_TASK_MAX_BLOCKS];

void pp_hw_task_submit(const AudioBlock *commands, u16 count)
{
    (void)commands;   /* always hw.sfd_current, block 0 of the buffer (hw_task_submit_frame.c) */
    if (count != 0) {
        AudioTask task;
        u32 k;

        MX_CHECK(count - 1, task_blocks);
        for (k = 0; k < count; k++)
            task_blocks[k] = *hw_command_block(k);
        task.commands = task_blocks;
        task.blocks = count;
        pp_audio_task_submit(&task);
        hw.task_pending = 1;
    }
}
