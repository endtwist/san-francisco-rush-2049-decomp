/*
 * audio_task_submit -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The argument is the address of the OSTask the original hands to the RSP; the native function takes the AudioTask the platform layer consumes
 * (nat_platform.h): the command list (OSTask word +0x30, data_ptr) and its length in blocks (word +0x34, data_size).
 */
#include "native/nat_thunk.h"
#include "native/nat_nb.h"
#include "native/nat_platform.h"

void audio_task_submit(const AudioTask *task);

static PPRet dc_thunk_audio_task_submit(const PPArg *a)
{
    PPRet r;
    AudioTask task;
    u32 os_task = a[0].v.i;

    memset(&r, 0, sizeof r);
    task.commands = (const AudioBlock *)nat_map_host(nb_get_u32(os_task + 0x30u));
    task.blocks = nb_get_u32(os_task + 0x34u);
    audio_task_submit(&task);
    return r;
}
const PPPortInfo dc_info_audio_task_submit = { "audio_task_submit", 0x8010FBE0u, "i", 'v', 32, dc_thunk_audio_task_submit, 'g' };
