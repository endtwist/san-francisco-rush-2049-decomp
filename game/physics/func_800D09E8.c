/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D09E8
 *   ROM addr : 0x800D09E8   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_800D09E8.c (byte-matched; lock src/blob/func_800D09E8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D09E8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D09E8(u32 arg0, u32 arg1);

/* func_800D09E8 @ 0x800D09E8: mechanically ported by port.py */
void pp_func_800D09E8(u32 arg0, u32 arg1)
{
    {
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((0)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((4)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((8)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((12)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((12)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((16)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((20)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u))))))));
    }
}

PPRet pp_thunk_func_800D09E8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D09E8((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D09E8 = { "func_800D09E8", 0x800D09E8u, "ii", 'v', 32, pp_thunk_func_800D09E8, 'g' };
