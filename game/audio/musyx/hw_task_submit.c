/*
 * hw_task_submit — MusyX hardware layer: sends the frame's commands to the
 * mixer.
 *
 * If `count` is not 0, hands the `count` 2576-byte command blocks at
 * `commands` to the host mixer as an AudioTask (nat_audio_task_submit; the
 * RSP microcode task, its boot / code / data sections, the cache write-back
 * and the scheduler hand-off of the original have no native counterpart)
 * and sets the task-pending flag hw.task_pending.
 *
 * ROM: 0x80011910 (208 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_platform.h"

void pp_hw_task_submit(const AudioBlock *commands, u16 count);

void pp_hw_task_submit(const AudioBlock *commands, u16 count)
{
    if (count != 0) {
        AudioTask task;

        task.commands = commands;
        task.blocks = count;
        nat_audio_task_submit(&task);
        hw.task_pending = 1;
    }
}
