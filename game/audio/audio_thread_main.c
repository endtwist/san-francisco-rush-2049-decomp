/*
 * audio_thread_main — body of the audio thread (id 9): one MusyX frame per scheduler retrace.
 *
 * Creates a message queue (SERVICE_QUEUE_AUDIO_CLIENT), registers it as a scheduler client and clears the clock accumulator. Then it loops on
 * osRecvMesg. A retrace message first waits, if the frame callback word (cb_frame) is set, until the scheduler's current task is no longer
 * the retrace task, then calls the frame callback (snd_audio_frame, the only one the game installs), then adds tick_len to clock, wrapping it at
 * 14400.0. A pre-NMI message calls snd_pre_nmi.
 *
 * The wait passes pp_spin() on each pass so the scheduler thread, which ends it, can run.
 *
 * ROM: 0x8008AA40 (420 bytes)
 */
#include "native/types.h"
#include "native/service_queues.h"
void snd_pre_nmi(void);

void snd_audio_frame(void);

void audio_thread_main(void *arg)
{
    static OSScClient client;   /* the thread's scheduler client record (lives as long as the thread) */
    OSMesg message = NULL;

    (void)arg;
    service_queue_create(SERVICE_QUEUE_AUDIO_CLIENT);
    sched_add_client(&client, service_queue(SERVICE_QUEUE_AUDIO_CLIENT));
    clock = 0.0f;
    while (1) {
        osRecvMesg(service_queue(SERVICE_QUEUE_AUDIO_CLIENT), &message, OS_MESG_BLOCK);
        switch (((const SchedMsg *)message)->type) {
        case SCHED_MSG_RETRACE:
            if (cb_frame != 0) {
                while (cur_aud != NULL && cur_aud == sched.rsp_task)
                    pp_spin();   /* wait while the scheduler's current task is the retrace task */
                snd_audio_frame();
            }
            clock = clock + tick_len;
            if (clock > 1.44e4f)
                clock = clock - 1.44e4f;
            break;
        case SCHED_MSG_PRENMI:
            snd_pre_nmi();
            break;
        }
    }
}
