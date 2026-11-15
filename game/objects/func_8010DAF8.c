/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010DAF8
 *   ROM addr : 0x8010DAF8   size: 192 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010DAF8.c (byte-matched; lock src/blob/func_8010DAF8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010DAF8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010DAF8(u32 arg0);

/* func_8010DAF8 @ 0x8010DAF8: mechanically ported by port.py */
void pp_func_8010DAF8(u32 arg0)
{
    {
        u32 temp_v0;
        u32 sp18;
        (sp18 = (u32)(((u32)(((u32)(((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))) * 48))) * 1u + (u32)(((u32)(0x80117530u))))))));
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((90)) * 1u)))), ((s16)(12)));
        (temp_v0 = (u32)(((u32)(((s32)pp_call_i(0x80090284u, "", "func_80090284", 0))))));
        if ((temp_v0 != (((u32)(0)))))
            {
                pp_st_s16(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), ((s16)(0)));
                pp_st_s32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((20)) * 1u)))), ((s32)(pp_ld_s32(((u32)((((u32)(((u32)(sp18))) + (u32)((12)) * 1u))))))));
                pp_st_u32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((12)) * 1u)))), arg0);
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((16)) * 1u)))), ((f32)(pp_ld_f32(0x801249C0u))));
                pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), ((u8)(((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u))))))) & 65529)))));
                pp_st_u32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((0)) * 1u)))), ((u32)(pp_ld_u32(0x801391F0u))));
                pp_st_u32(0x801391F0u, temp_v0);
                pp_call_v(0x800FEA00u, "iiii", "stat_lap_split", 4, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(0x8011754Cu))) + (u32)(((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))) * 48))) * 1u))))))), pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))))), pp_ai((u32)(((u32)(((u32)(arg0))) + (u32)(56) * 1u))), pp_ai((u32)(2)));
            }
    }
}

PPRet pp_thunk_func_8010DAF8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010DAF8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010DAF8 = { "func_8010DAF8", 0x8010DAF8u, "i", 'v', 32, pp_thunk_func_8010DAF8, 'g' };
