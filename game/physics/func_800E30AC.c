/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E30AC
 *   ROM addr : 0x800E30AC   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E30AC.c (byte-matched; lock src/blob/func_800E30AC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E30AC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E30AC(u32 arg0);

/* func_800E30AC @ 0x800E30AC: mechanically ported by port.py */
void pp_func_800E30AC(u32 arg0)
{
    {
        f32 temp_f0;
        s16 temp_v0;
        (temp_v0 = (s16)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1012)) * 1u)))))));
        if ((((s32)(temp_v0)) >= 2))
            {
                (temp_f0 = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1812)) * 1u)))))));
                if ((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1624)) * 1u))))) < temp_f0))
                    {
                        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1012)) * 1u)))), ((s16)(((((s32)(temp_v0)) - 1)))));
                        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1624)) * 1u)))), ((f32)(((temp_f0 + 0x1.0000000000000p+0f)))));
                    }
            }
    }
}

PPRet pp_thunk_func_800E30AC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E30AC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E30AC = { "func_800E30AC", 0x800E30ACu, "i", 'v', 32, pp_thunk_func_800E30AC, 'g' };
