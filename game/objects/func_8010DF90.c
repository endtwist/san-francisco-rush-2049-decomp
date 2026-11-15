/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010DF90
 *   ROM addr : 0x8010DF90   size: 364 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010DF90.c (byte-matched; lock src/blob/func_8010DF90.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010DF90.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010DF90(u32 arg0);

/* func_8010DF90 @ 0x8010DF90: mechanically ported by port.py */
void pp_func_8010DF90(u32 arg0)
{
    {
        s8 temp_a2;
        u32 temp_s1;
        (temp_a2 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u)))))));
        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), ((u8)(((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u))))))) & 65531)))));
        (temp_s1 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((108)) * 1u)))))));
        if ((((((s32)(pp_ld_s8((((u32)(((u32)(0x80152B74u))) + (u32)(((((s32)(temp_a2)) * 952))) * 1u))))) >= 0)) && ((((s32)pp_call_i(0x800F7A98u, "ii", "func_800F7A98", 2, pp_ai((u32)(((s32)(temp_a2)))), pp_ai((u32)(((s32)(pp_ld_u16(((u32)((((u32)(((u32)(temp_s1))) + (u32)((74)) * 1u))))))))))) == 0))))
            {
                pp_call_v(0x800F7C20u, "ii", "linear_interp", 2, pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))))), pp_ai((u32)(((s32)(pp_ld_u16(((u32)((((u32)(((u32)(temp_s1))) + (u32)((74)) * 1u))))))))));
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((12)) * 1u))))))), pp_ai((u32)(1)), pp_ai((u32)((1 << ((((s32)(pp_ld_s8((((u32)(((u32)(0x80152B74u))) + (u32)(((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))) * 952))) * 1u)))))) & 31)))));
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_s1))) + (u32)((0)) * 1u))))))), pp_ai((u32)(1)), pp_ai((u32)((1 << ((((s32)(pp_ld_s8((((u32)(((u32)(0x80152B74u))) + (u32)(((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))) * 952))) * 1u)))))) & 31)))));
                if ((((s32)((({ u32 _t1 = ((u32)((((u32)(((u32)(temp_s1))) + (u32)((72)) * 1u)))); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) & (s32)((~((1 << ((((s32)(pp_ld_s8((((u32)(((u32)(0x80152B74u))) + (u32)(((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))) * 952))) * 1u)))))) & 31))))))); })))) == 0))
                    {
                        pp_st_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), ((u8)(((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u))))))) | 128)))));
                    }
                pp_call_v(0x800FEA00u, "iiii", "stat_lap_split", 4, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(0x8011754Cu))) + (u32)(((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))) * 48))) * 1u))))))), pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((92)) * 1u))))))))), pp_ai((u32)(((u32)(((u32)(arg0))) + (u32)(56) * 1u))), pp_ai((u32)(2)));
            }
    }
}

PPRet pp_thunk_func_8010DF90(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010DF90((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010DF90 = { "func_8010DF90", 0x8010DF90u, "i", 'v', 32, pp_thunk_func_8010DF90, 'g' };
