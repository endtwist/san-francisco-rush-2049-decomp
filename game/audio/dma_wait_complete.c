/* OVERRIDE of dma_wait_complete (ROM 0x8008AA40, 420 bytes, subsystem audio) — hand-maintained.
 *   forked from: gen/audio/dma_wait_complete.c
 *   generated-hash: 6a65aa37b778
 *   reason: the busy wait on the scheduler's current task (0x8002AFA0 == sc->cur, ROM bnel loop) is ended by
 *     another thread; the generated empty loop never yields, so the port calls pp_spin() once per iteration
 *     (pp_rt.h: the boot kernel runs the other threads; the oracle's spin= models the writer; docs/119 sec. 7).
 * Replaces the generated body in the build and the registry (docs/058). */
#include "pp_rt.h"

static void pp_controller_rumble_thunk(void);
void pp_dma_wait_complete(u32 arg);

static /* controller_rumble_thunk @ 0x8008AA20: mechanically ported by port.py */
void pp_controller_rumble_thunk(void)
{
    {
        pp_call_v(0x800205E4u, "", "func_800205E4", 0);
    }
}

/* dma_wait_complete @ 0x8008AA40: mechanically ported by port.py */
void pp_dma_wait_complete(u32 arg)
{
    PP_FRAME(_fp, 16);
    {
        pp_st_u32((_fp + 8), ((u32)(0)));
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x80152788u)), pp_ai((u32)(0x801527A8u)), pp_ai((u32)(8)));
        pp_call_v(0x800005D4u, "iii", "osScAddClient", 3, pp_ai((u32)(((u32)(0x8002E8E8u)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(0x80152788u)));
        pp_st_f32(0x80152748u, 0x0.0p+0f);
        while (1)
            {
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152788u)), pp_ai((u32)(((u32)((_fp + 8))))), pp_ai((u32)(1))));
                switch (((s32)(pp_ld_s16(pp_ld_u32((_fp + 8))))))
                    {
                        case 1:
                            if ((pp_ld_u32(0x8011EAA8u) != ((u32)(0))))
                                {
                                    while (((pp_ld_u32(0x8002AFA0u) != ((u32)(0))) && (pp_ld_u32(0x8002AFA0u) == pp_ld_u32((0x8002E8E8u + 628 /*.cur*/)))))
                                        {
                                            pp_spin();   /* ROM: busy wait while the scheduler's current task is the retrace task; the scheduler thread ends it (docs/118, docs/119) */
                                        }
                                    pp_call_v((u32)(pp_ld_u32(0x8011EAA8u)), "i", "indirect", 1, pp_ai((u32)(pp_ld_u32(0x8011EAA8u))));
                                }
                        ({ u32 _t1 = 0x80152748u; pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32(0x8002AFB8u)))); });
                        if ((pp_ld_f32(0x80152748u) > 0x1.c200000000000p+13f))
                            {
                                ({ u32 _t2 = 0x80152748u; pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) - (f32)(0x1.c200000000000p+13f))); });
                            }
                        break;
                        case 4:
                            pp_controller_rumble_thunk();
                        break;
                    }
            }
    }
}

PPRet pp_thunk_dma_wait_complete(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dma_wait_complete((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dma_wait_complete = { "dma_wait_complete", 0x8008AA40u, "i", 'v', 32, pp_thunk_dma_wait_complete, 'o' };
