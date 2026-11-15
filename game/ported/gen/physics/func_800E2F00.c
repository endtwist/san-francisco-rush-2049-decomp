/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E2F00
 *   ROM addr : 0x800E2F00   size: 428 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E2F00.c (byte-matched; lock src/blob/func_800E2F00.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E2F00.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E2F00(u32 arg0);

/* func_800E2F00 @ 0x800E2F00: mechanically ported by port.py */
void pp_func_800E2F00(u32 arg0)
{
    {
        if ((((s32)(pp_ld_s8((arg0 + 1600 /*CarE.f640*/)))) != 0))
            {
                pp_st_f32((arg0 + 1028 /*CarE.f404*/), ((f32)(((s16)pp_call_i(0x800E2D18u, "iiii", "func_800E2D18", 4, pp_ai((u32)(((u32)(arg0)))), pp_ai((u32)(((s16)(pp_f2i_s32(((pp_ld_f32((arg0 + 1032 /*CarE.f408*/)) * pp_ld_f32(0x801243E0u)))))))), pp_ai((u32)(((s16)(0)))), pp_ai((u32)(pp_ld_s32((arg0 + 1036 /*CarE.f40C*/)))))))));
            }
        else
            if ((((s32)(pp_ld_s16((arg0 + 1012 /*CarE.f3F4*/)))) < 0))
                {
                    pp_st_f32((arg0 + 1028 /*CarE.f404*/), ((f32)(((s16)pp_call_i(0x800E2D18u, "iiii", "func_800E2D18", 4, pp_ai((u32)(((u32)(arg0)))), pp_ai((u32)(((s16)(pp_f2i_s32(((pp_ld_f32((arg0 + 1032 /*CarE.f408*/)) * pp_ld_f32(0x801243E4u)))))))), pp_ai((u32)(((s16)(pp_f2i_s32(((pp_ld_f32((arg0 + 976 /*CarE.f3D0*/)) * 0x1.0000000000000p+7f))))))), pp_ai((u32)(pp_ld_s32((arg0 + 1036 /*CarE.f40C*/)))))))));
                }
            else
                {
                    pp_st_f32((arg0 + 1028 /*CarE.f404*/), ((f32)(((s16)pp_call_i(0x800E2D18u, "iiii", "func_800E2D18", 4, pp_ai((u32)(((u32)(arg0)))), pp_ai((u32)(((s16)(pp_f2i_s32(((pp_ld_f32((arg0 + 1032 /*CarE.f408*/)) * pp_ld_f32(0x801243E8u)))))))), pp_ai((u32)(((s16)(pp_f2i_s32(((pp_ld_f32((arg0 + 976 /*CarE.f3D0*/)) * 0x1.0000000000000p+7f))))))), pp_ai((u32)(pp_ld_s32((arg0 + 1036 /*CarE.f40C*/)))))))));
                }
        if (((((pp_ld_s32((arg0 + 1556 /*CarE.f614*/)) == 1) || (pp_ld_s32((arg0 + 1556 /*CarE.f614*/)) == 2))) && (((pp_ld_s32((arg0 + 1560 /*CarE.f618*/)) == 1) || (pp_ld_s32((arg0 + 1560 /*CarE.f618*/)) == 2)))))
            {
                pp_st_f32((arg0 + 1028 /*CarE.f404*/), (pp_ld_f32((arg0 + 1028 /*CarE.f404*/)) * 0x1.8000000000000p+0f));
            }
        if (((((s32)(pp_ld_s8((arg0 + 10 /*CarE.fA*/)))) != 0) && (((s32)(pp_ld_s16((arg0 + 1012 /*CarE.f3F4*/)))) != 4)))
            {
                pp_st_f32((arg0 + 1028 /*CarE.f404*/), (pp_ld_f32((arg0 + 1028 /*CarE.f404*/)) * pp_ld_f32(0x801243ECu)));
            }
    }
}

PPRet pp_thunk_func_800E2F00(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E2F00((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E2F00 = { "func_800E2F00", 0x800E2F00u, "i", 'v', 32, pp_thunk_func_800E2F00, 'g' };
