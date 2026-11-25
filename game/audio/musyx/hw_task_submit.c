/*
 * hw_task_submit — MusyX hardware layer: sends the frame's commands to the
 * mixer.
 *
 * If `count` is not 0, hands the `count` command blocks at
 * `commands` to the submit hook (snd_hook_0, which the sound hook table always sets to audio_task_submit: the AudioTask goes to the host mixer
 * and its reply to the audio reply queue; the RSP microcode task, its boot / code / data sections and the cache write-back of the original have
 * no native counterpart) and sets the task-pending flag hw.task_pending, which hw_task_wait answers by receiving that reply.
 *
 * ROM: 0x80011910 (208 bytes)
 */
#include "native/types.h"
#include "native/nat_platform.h"
#include "musyx.h"

void pp_audio_task_submit(const AudioTask *task);


void pp_hw_task_submit(const AudioBlock *commands, u16 count)
{
    if (count != 0) {
        AudioTask task;

        task.commands = commands;
        task.blocks = count;
        pp_audio_task_submit(&task);
        hw.task_pending = 1;
    }
}
