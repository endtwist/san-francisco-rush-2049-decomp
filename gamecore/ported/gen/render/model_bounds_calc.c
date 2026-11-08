/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : model_bounds_calc
 *   ROM addr : 0x8008B26C   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/func_8008B640/group.c (byte-matched; lock src/blob/groups/func_8008B640/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/model_bounds_calc.c (see docs/058). */
#include "pp_rt.h"

s32 pp_model_bounds_calc(s32 flag, u32 obj);

/* model_bounds_calc @ 0x8008B26C: mechanically ported by port.py */
s32 pp_model_bounds_calc(s32 flag, u32 obj)
{
    {
        if (flag)
            {
                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s16((obj + 6 /*.model*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
            }
        else
            {
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16((obj + 6 /*.model*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
            }
        return flag;
    }
}

PPRet pp_thunk_model_bounds_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_model_bounds_calc((s32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_model_bounds_calc = { "model_bounds_calc", 0x8008B26Cu, "ii", 'i', 32, pp_thunk_model_bounds_calc, 'g' };
