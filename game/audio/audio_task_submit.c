/*
 * audio_task_submit — hands an audio task to the mixer and reports it done.
 *
 * The task is its command list (an AudioTask: the first AudioBlock and their number). The platform hands it to the host mixer
 * (nat_audio_task_submit, as hw_task_submit does) and the reply message (NULL) goes to the audio reply queue (NAT_Q_AUDIO_REPLY), the
 * message the scheduler sends when its RSP task is done.
 *
 * ROM: 0x8010FBE0 (128 bytes)
 */
#include "native/types.h"
#include "native/nat_queues.h"

void pp_audio_task_submit(const AudioTask *task)
{
    nat_audio_task_submit(task);
    osSendMesg(nat_queue(NAT_Q_AUDIO_REPLY), NULL, OS_MESG_BLOCK);
}
