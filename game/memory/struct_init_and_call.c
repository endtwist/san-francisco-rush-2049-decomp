/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : struct_init_and_call
 *   ROM addr : 0x8010FD1C   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/struct_init_and_call.c (byte-matched; lock src/blob/struct_init_and_call.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/struct_init_and_call.c (see docs/058). */
#include "pp_rt.h"

s32 pp_struct_init_and_call(s32 arg0, s32 arg1, s32 arg2);

/* struct_init_and_call @ 0x8010FD1C: mechanically ported by port.py */
s32 pp_struct_init_and_call(s32 arg0, s32 arg1, s32 arg2)
{
    {
        if ((arg1 != 0))
            {
                pp_st_s32((0x80153F10u + 8 /*.arg*/), arg0);
                pp_st_s16((0x80153F10u + 2 /*.id*/), ((s16)(arg1)));
                pp_st_s32((0x80153F10u + 12 /*.aux*/), arg2);
                pp_st_s16((0x80153F10u + 4 /*.count*/), ((s16)(0)));
                pp_st_s8((0x80153F10u + 0 /*.active*/), ((s8)(1)));
                ((s32)pp_call_i(0x8008ABE4u, "", "func_8008ABE4", 0));
            }
        return 1;
    }
}

PPRet pp_thunk_struct_init_and_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_struct_init_and_call((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_struct_init_and_call = { "struct_init_and_call", 0x8010FD1Cu, "iii", 'i', 32, pp_thunk_struct_init_and_call, 'g' };
