/*
 * audio_thread_main — body of the audio thread (id 9): one MusyX frame per scheduler retrace.
 *
 * Creates a message queue (NAT_Q_AUDIO_CLIENT), registers it as a scheduler client and clears the clock accumulator. Then it loops on
 * osRecvMesg. A retrace message first waits, if the frame callback word (cb_frame) is set, until the scheduler's current task is no longer
 * the retrace task, then calls the frame callback (snd_audio_frame, the only one the game installs), then adds tick_len to clock, wrapping it at
 * 14400.0. A pre-NMI message calls snd_pre_nmi.
 *
 * The wait passes pp_spin() on each pass so the scheduler thread, which ends it, can run.
 *
 * ROM: 0x8008AA40 (420 bytes)
 * dc-park: yes   (a thread main that never returns: a case ends at the first blocking osRecvMesg the recorded call log has no answer for)
 */
#include "native/types.h"
#include "native/nat_queues.h"
void pp_snd_pre_nmi(void);

void pp_snd_audio_frame(void);

void pp_audio_thread_main(void *arg)
{
    static OSScClient client;   /* the thread's scheduler client record (lives as long as the thread) */
    OSMesg message = NULL;

    (void)arg;
    nat_queue_create(NAT_Q_AUDIO_CLIENT);
    nat_sched_add_client(&client, nat_queue(NAT_Q_AUDIO_CLIENT));
    clock = 0.0f;
    while (1) {
        osRecvMesg(nat_queue(NAT_Q_AUDIO_CLIENT), &message, OS_MESG_BLOCK);
        switch (((const NatSchedMsg *)message)->type) {
        case NAT_SCHED_MSG_RETRACE:
            if (cb_frame != 0) {
                while (cur_aud != NULL && cur_aud == sched.rsp_task)
                    pp_spin();   /* wait while the scheduler's current task is the retrace task */
                pp_snd_audio_frame();
            }
            clock = clock + tick_len;
            if (clock > 1.44e4f)
                clock = clock - 1.44e4f;
            break;
        case NAT_SCHED_MSG_PRENMI:
            pp_snd_pre_nmi();
            break;
        }
    }
}
