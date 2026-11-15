/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010E828
 *   ROM addr : 0x8010E828   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010E828.c (byte-matched; lock src/blob/func_8010E828.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010E828.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010E828(u32 arg0, s16 arg1);

/* func_8010E828 @ 0x8010E828: mechanically ported by port.py */
void pp_func_8010E828(u32 arg0, s16 arg1)
{
    {
        u32 new_var;
        s32 new_var2;
        u32 sp1C;
        s16 var_v1;
        u32 temp_v0;
        if ((((s32)(arg1)) == 0))
            {
                ((s32)pp_call_i(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(arg0)), pp_ai((u32)(1))));
            }
        if ((pp_ld_s32(0x801170FCu) == 0))
            {
                (new_var = (u32)(pp_ld_u32((((u32)((((u32)((((u32)(arg0)))) + (u32)(12) * 1u))))))));
                (temp_v0 = (u32)(new_var));
                (new_var2 = (s32)(pp_ld_s32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(108) * 1u))))))));
                (var_v1 = (s16)(pp_ld_s16((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(90) * 1u))))))));
                if ((((s32)(var_v1)) != 0))
                    {
                        pp_st_s16((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(90) * 1u))))), ((s16)(((((s32)(var_v1)) - 1)))));
                        (sp1C = (u32)(temp_v0));
                        ((s32)pp_call_i(0x800D03DCu, "ii", "sound_position_set", 2, pp_ai((u32)(new_var2)), pp_ai((u32)(((u32)((((u32)(temp_v0)))) + (u32)(20) * 1u)))));
                        (var_v1 = (s16)(pp_ld_s16((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(90) * 1u))))))));
                    }
                if ((((s32)(var_v1)) == 0))
                    {
                        ((s32)pp_call_i(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(arg0)), pp_ai((u32)(1))));
                    }
            }
    }
}

PPRet pp_thunk_func_8010E828(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010E828((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010E828 = { "func_8010E828", 0x8010E828u, "ii", 'v', 32, pp_thunk_func_8010E828, 'g' };
