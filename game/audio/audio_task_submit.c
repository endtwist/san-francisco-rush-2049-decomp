/*
 * audio_task_submit — hands an audio task to the mixer and reports it done.
 *
 * The original fills the scheduler task record (type 2, reply queue = the audio queue, reply message 0), copies the 64-byte OSTask into it and sends
 * the record to the scheduler's task queue and the message 670 to its command queue, both blocking; the scheduler runs the RSP task and sends the
 * reply message to the audio queue. There is no RSP and no scheduler task record natively: the task is its command list (an AudioTask, the first
 * AudioBlock and their number), the platform hands it to the host mixer (nat_audio_task_submit, as hw_task_submit does) and the reply message
 * (NULL) goes to the audio reply queue (NAT_Q_AUDIO_REPLY).
 *
 * ROM: 0x8010FBE0 (128 bytes)
 * Native: the task is the typed AudioTask; the thunk reads the OSTask's data pointer (+0x30) and block count (+0x34) from the image words.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_queues.h"

void pp_audio_task_submit(const AudioTask *task);

void pp_audio_task_submit(const AudioTask *task)
{
    nat_audio_task_submit(task);
    osSendMesg(nat_queue(NAT_Q_AUDIO_REPLY), NULL, OS_MESG_BLOCK);
}

PPRet pp_thunk_audio_task_submit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 os_task = a[0].v.i;
    AudioTask task;
    task.commands = (const AudioBlock *)nat_map_host(nb_get_u32(os_task + 0x30u));
    task.blocks = nb_get_u32(os_task + 0x34u);
    pp_audio_task_submit(&task);
    return r;
}
const PPPortInfo pp_info_audio_task_submit = { "audio_task_submit", 0x8010FBE0u, "i", 'v', 32, pp_thunk_audio_task_submit, 'g' };
