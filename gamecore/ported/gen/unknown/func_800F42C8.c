/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F42C8
 *   ROM addr : 0x800F42C8   size: 240 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F42C8.c (byte-matched; lock src/blob/func_800F42C8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F42C8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F42C8(s32 arg0);

/* func_800F42C8 @ 0x800F42C8: mechanically ported by port.py */
void pp_func_800F42C8(s32 arg0)
{
    {
        u32 var_s0;
        u32 new_var3;
        u32 new_var2;
        u32 temp_s0;
        s32 new_var;
        (temp_s0 = (u32)(((u32)(((pp_ld_s32(pp_ld_u32((((u32)((((u32)(pp_ld_u32(pp_ld_u32((((u32)((((u32)((((u32)((0x8014A160u))))) + (u32)(((((s32)(pp_ld_u8(0x801543D4u))) * 76))) * 1u)))))))) + (u32)(44) * 1u))))))) + 1780))))));
        pp_call_v(0x800F34D8u, "", "net_session_update", 0);
        do
            {
                ({ u32 _t1 = 0x80154628u; pp_st_s8(_t1, (s8)((s32)pp_ld_s8(_t1) - (s32)(1))); });
                ((s32)pp_call_i(0x800DC628u, "ii", "func_800DC628", 2, pp_ai((u32)(((u16)(86u)))), pp_ai((u32)(((u16)(14u))))));
                ((s32)pp_call_i(0x800DC1ACu, "ii", "func_800DC1AC", 2, pp_ai((u32)(((u32)(pp_ld_s8((((u32)((((u32)((((u32)(temp_s0)))) + (u32)(8) * 1u)))))))))), pp_ai((u32)(3u))));
                (new_var3 = (u32)(((u32)((((u32)((((u32)(temp_s0)))) + (u32)(5) * 1u))))));
                ((s32)pp_call_i(0x800DC1ACu, "ii", "func_800DC1AC", 2, pp_ai((u32)(((u32)(pp_ld_u8(new_var3))))), pp_ai((u32)(1u))));
                ((s32)pp_call_i(0x800DC1ACu, "ii", "func_800DC1AC", 2, pp_ai((u32)(((u32)(pp_ld_s8((((u32)((((u32)((((u32)(temp_s0)))) - (u32)((-9)) * 1u)))))))))), pp_ai((u32)(5u))));
                ((s32)pp_call_i(0x800DC1ACu, "ii", "func_800DC1AC", 2, pp_ai((u32)(pp_ld_u32((((u32)((((u32)((((u32)(temp_s0)))) + (u32)(12) * 1u)))))))), pp_ai((u32)(20u))));
                ((s32)pp_call_i(0x800DC1ACu, "ii", "func_800DC1AC", 2, pp_ai((u32)(((u32)(pp_ld_u8((((u32)((((u32)((((u32)(temp_s0)))) + (u32)(7) * 1u)))))))))), pp_ai((u32)(3u))));
                (var_s0 = (u32)(((u32)(0x80154450u))));
                do
                    {
                        ((s32)pp_call_i(0x800DC1ACu, "ii", "func_800DC1AC", 2, pp_ai((u32)(((u32)(pp_ld_u16((((u32)((((u32)((((u32)(var_s0)))) + (u32)(2) * 1u)))))))))), pp_ai((u32)(9u))));
                        (var_s0 += (u32)(76) * 1u);
                    }
                while ((var_s0 != (((u32)(0x80154618u)))));
                pp_call_v(0x800DC3F8u, "i", "tournament_trophy_award", 1, pp_ai((u32)(arg0)));
            }
        while (0);
    }
}

PPRet pp_thunk_func_800F42C8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F42C8((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F42C8 = { "func_800F42C8", 0x800F42C8u, "i", 'v', 32, pp_thunk_func_800F42C8, 'g' };
