/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A5518
 *   ROM addr : 0x800A5518   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A5518.c (byte-matched; lock src/blob/func_800A5518.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A5518.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A5518(s32 arg0, s32 arg1, s32 arg2);

/* func_800A5518 @ 0x800A5518: mechanically ported by port.py */
void pp_func_800A5518(s32 arg0, s32 arg1, s32 arg2)
{
    {
        u32 temp_v0;
        (temp_v0 = (u32)(((u32)(((u32)((((u32)(((arg0 * 72))) * 1u + (u32)(((u32)(0x8017A510u)))))))))));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((0)) * 1u)))), arg1);
        pp_st_s32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), arg2);
    }
}

PPRet pp_thunk_func_800A5518(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A5518((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A5518 = { "func_800A5518", 0x800A5518u, "iii", 'v', 32, pp_thunk_func_800A5518, 'g' };
