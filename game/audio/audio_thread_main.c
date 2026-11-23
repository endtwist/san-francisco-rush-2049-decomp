/*
 * audio_thread_main — body of the audio thread (id 9): one MusyX frame per scheduler retrace.
 *
 * Creates a message queue (8 slots, NAT_Q_AUDIO_CLIENT), registers it as a scheduler client and clears the float accumulator. Then it loops on osRecvMesg. A retrace
 * message (type 1) first waits, if the frame callback word (cb_frame) is set, until the scheduler's current task is no longer the retrace task,
 * then calls the callback, then adds the step (tick_len) to the accumulator (clock), wrapping it at 14400.0. A pre-NMI message (type 4) calls
 * snd_pre_nmi through a small wrapper (ROM 0x8008AA20).
 *
 * The wait is a busy loop on the original; here each pass calls pp_spin() so the scheduler thread, which ends the wait, can run.
 *
 * ROM: 0x8008AA40 (420 bytes)
 * dc-park: yes   (a thread main that never returns: a case ends at the first blocking osRecvMesg the recorded call log has no answer for)
 * Native: the scheduler client record is a static of the file (the scheduler keeps its address; the thread never returns), the queue and the thread are
 * platform handles (nat_queues.h). A message is a pointer to the record the scheduler posts (NatSchedMsg: its first s16 is the kind). The frame callback is a code
 * address of the game (the only target the game installs is snd_audio_frame: called directly while the word is set).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"
void pp_snd_pre_nmi(void);

void pp_audio_thread_main(void *arg);
void pp_snd_audio_frame(void);

static void controller_rumble_thunk(void)
{
    pp_snd_pre_nmi();
}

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
                while (cur_aud != 0 && cur_aud == nat_map_n64(sched.rsp_task))
                    pp_spin();   /* ROM: busy wait while the scheduler's current task is the retrace task; the scheduler thread ends it */
                pp_snd_audio_frame();   /* the only frame callback the game installs (NAT_AF_SND_AUDIO_FRAME) */
            }
            clock = clock + tick_len;
            if (clock > 1.44e4f)
                clock = clock - 1.44e4f;
            break;
        case NAT_SCHED_MSG_PRENMI:
            controller_rumble_thunk();
            break;
        }
    }
}

PPRet pp_thunk_audio_thread_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_thread_main(NULL);
    return r;
}
const PPPortInfo pp_info_audio_thread_main = { "audio_thread_main", 0x8008AA40u, "i", 'v', 32, pp_thunk_audio_thread_main, 'o' };
