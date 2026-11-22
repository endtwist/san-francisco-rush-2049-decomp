/*
 * audio_thread_main — body of the audio thread (id 9): one MusyX frame per scheduler retrace.
 *
 * Creates a message queue (8 slots), registers it as a scheduler client and clears the float accumulator. Then it loops on osRecvMesg. A retrace
 * message (type 1) first waits, if the frame callback word (cb_frame) is set, until the scheduler's current task is no longer the retrace task,
 * then calls the callback, then adds the step (tick_len) to the accumulator (clock), wrapping it at 14400.0. A pre-NMI message (type 4) calls
 * snd_pre_nmi through a small wrapper (ROM 0x8008AA20).
 *
 * The wait is a busy loop on the original; here each pass calls pp_spin() so the scheduler thread, which ends the wait, can run.
 *
 * ROM: 0x8008AA40 (420 bytes)
 * dc-park: yes   (a thread main that never returns: a case ends at the first blocking osRecvMesg the recorded call log has no answer for)
 * Native: the scheduler client record and the received message word are one local that lives as long as the thread (the scheduler keeps the
 * client's address; nat_local_addr names it for the callees that still take N64 addresses and is never released: the function does not return).
 * A message is the record the scheduler posts; its first s16 is the kind. The frame callback is a code address of the game
 * (the only target the game installs is snd_audio_frame: called directly while the word is set).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"
void pp_snd_pre_nmi(void);

#define SCHEDULER 0x8002E8E8u    /* the scheduler (client list owner); the platform creates it */
#define AUDIO_QUEUE 0x80152788u  /* the audio thread's message queue (8 slots at 0x801527A8) */

void pp_audio_thread_main(u32 arg);
void pp_snd_audio_frame(void);

static void controller_rumble_thunk(void)
{
    pp_snd_pre_nmi();
}

void pp_audio_thread_main(u32 arg)
{
    static struct {
        u8 client[8];    /* the OSScClient: next client, message queue (bytes in N64 order, as the callees write them) */
        u32 message;     /* the message word osRecvMesg stores (a host word: the callee's write into the local is applied as a word) */
    } frame;
    u32 fa;

    (void)arg;
    memset(&frame, 0, sizeof frame);
    fa = nat_local_addr(&frame, sizeof frame);
    rom_osCreateMesgQueue(AUDIO_QUEUE, 0x801527A8u, 8);
    osScAddClient(SCHEDULER, fa, AUDIO_QUEUE);
    clock = 0.0f;
    while (1) {
        rom_osRecvMesg(AUDIO_QUEUE, fa + (u32)offsetof(__typeof__(frame), message), 1);
        switch ((s32)(s16)(nat_peek_u32(frame.message) >> 16)) {
        case 1:
            if (cb_frame != 0) {
                while (cur_aud != 0 && cur_aud == nat_map_n64(sched.rsp_task))
                    pp_spin();   /* ROM: busy wait while the scheduler's current task is the retrace task; the scheduler thread ends it */
                pp_snd_audio_frame();   /* the only frame callback the game installs (NAT_AF_SND_AUDIO_FRAME) */
            }
            clock = clock + tick_len;
            if (clock > 1.44e4f)
                clock = clock - 1.44e4f;
            break;
        case 4:
            controller_rumble_thunk();
            break;
        }
    }
}

PPRet pp_thunk_audio_thread_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_thread_main(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_thread_main = { "audio_thread_main", 0x8008AA40u, "i", 'v', 32, pp_thunk_audio_thread_main, 'o' };
