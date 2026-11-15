/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : task_complete_signal
 *   ROM addr : 0x8008AC74   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_task_complete_signal/group.c (byte-matched; lock src/blob/groups/codex_task_complete_signal/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/task_complete_signal.c (see docs/058). */
#include "pp_rt.h"

void pp_task_complete_signal(s32 arg0);

/* task_complete_signal @ 0x8008AC74: mechanically ported by port.py */
void pp_task_complete_signal(s32 arg0)
{
    {
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(((u32)(0x80153E68u)))), pp_ai((u32)(((u32)(0x80153EF0u)))), pp_ai((u32)(1)));
        pp_st_s8(((u32)((((u32)(((u32)((0x80153F10u)))) + (u32)((0)) * 1u)))), ((s8)(0)));
        for (; ; )
            {
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80153E68u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                if ((((s32)pp_call_i(0x8008ABE4u, "", "func_8008ABE4", 0)) == 0))
                    {
                        pp_st_s8(((u32)((((u32)(((u32)((0x80153F10u)))) + (u32)((0)) * 1u)))), ((s8)(0)));
                        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x80153F10u)))) + (u32)((12)) * 1u))))))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(1))));
                    }
            }
    }
}

PPRet pp_thunk_task_complete_signal(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_task_complete_signal((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_task_complete_signal = { "task_complete_signal", 0x8008AC74u, "i", 'v', 32, pp_thunk_task_complete_signal, 'g' };
