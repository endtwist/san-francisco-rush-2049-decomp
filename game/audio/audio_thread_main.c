/*
 * audio_thread_main — body of the audio thread (id 9): one MusyX frame per
 * scheduler retrace.
 *
 * Creates a message queue (0x80152788, 8 slots), registers it as a scheduler
 * client of 0x8002E8E8 and clears the float accumulator at 0x80152748. Then it
 * loops on osRecvMesg. A retrace message (type 1) first waits, if the frame
 * callback word 0x8011EAA8 is set, until the scheduler's current task is no
 * longer the retrace task, then calls the callback, then adds the step at
 * 0x8002AFB8 to the accumulator, wrapping it at 14400.0. A pre-NMI message
 * (type 4) calls snd_pre_nmi through a small wrapper (ROM 0x8008AA20).
 *
 * The wait is a busy loop on the original; here each pass calls pp_spin() so
 * the scheduler thread, which ends the wait, can run.
 *
 * ROM: 0x8008AA40 (420 bytes)
 */
#include "pp_rt.h"

static void pp_controller_rumble_thunk(void);
void pp_audio_thread_main(u32 arg);

static
void pp_controller_rumble_thunk(void)
{
    {
        pp_call_v(0x800205E4u, "", "snd_pre_nmi", 0);
    }
}

void pp_audio_thread_main(u32 arg)
{
    PP_FRAME(_fp, 16);
    {
        pp_st_u32(_fp + 8, 0);
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x80152788u), pp_ai(0x801527A8u), pp_ai(8));
        pp_call_v(0x800005D4u, "iii", "osScAddClient", 3, pp_ai(0x8002E8E8u), pp_ai(_fp + 0), pp_ai(0x80152788u));
        pp_st_f32(0x80152748u, 0.0f);
        while (1)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152788u), pp_ai(_fp + 8), pp_ai(1));
                switch ((s32)pp_ld_s16(pp_ld_u32(_fp + 8)))
                    {
                        case 1:
                            if (pp_ld_u32(0x8011EAA8u) != 0)
                                {
                                    while (pp_ld_u32(0x8002AFA0u) != 0 && pp_ld_u32(0x8002AFA0u) == pp_ld_u32(0x8002E8E8u + 628 /*.cur*/))
                                        {
                                            pp_spin();   /* ROM: busy wait while the scheduler's current task is the retrace task; the scheduler thread ends it */
                                        }
                                    pp_call_v(pp_ld_u32(0x8011EAA8u), "i", "indirect", 1, pp_ai(pp_ld_u32(0x8011EAA8u)));
                                }
                        pp_st_f32(0x80152748u, pp_ld_f32(0x80152748u) + pp_ld_f32(0x8002AFB8u));
                        if (pp_ld_f32(0x80152748u) > 1.44e4f)
                            {
                                pp_st_f32(0x80152748u, pp_ld_f32(0x80152748u) - 1.44e4f);
                            }
                        break;
                        case 4:
                            pp_controller_rumble_thunk();
                        break;
                    }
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
