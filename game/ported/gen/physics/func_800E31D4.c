/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E31D4
 *   ROM addr : 0x800E31D4   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E31D4.c (byte-matched; lock src/blob/func_800E31D4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E31D4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E31D4(u32 m);

/* func_800E31D4 @ 0x800E31D4: mechanically ported by port.py */
void pp_func_800E31D4(u32 m)
{
    {
        f32 modupshiftangvel;
        f32 moddownshiftangvel;
        f32 fact;
        (fact = (f32)((((pp_ld_f32((m + 976 /*Model2056.throttle*/)) + ((f32)(0x1.8000000000000p+1)))) * ((f32)(0x1.0000000000000p-2)))));
        (modupshiftangvel = (f32)(((pp_ld_f32((pp_ld_u32((m + 4 /*Model2056.tuning*/)) + 20 /*Tuning.shift_gain*/)) * pp_ld_f32((pp_ld_u32((m + 0 /*Model2056.parameters*/)) + 172 /*Parameters.upshift*/))) * fact)));
        (moddownshiftangvel = (f32)(((pp_ld_f32((pp_ld_u32((m + 4 /*Model2056.tuning*/)) + 20 /*Tuning.shift_gain*/)) * pp_ld_f32((pp_ld_u32((m + 0 /*Model2056.parameters*/)) + 176 /*Parameters.downshift*/))) * fact)));
        if (((((s32)(pp_ld_s16((m + 1014 /*Model2056.commandgear*/)))) == 0) || (((s32)(pp_ld_s16((m + 1014 /*Model2056.commandgear*/)))) == (-1))))
            {
                pp_st_s16((m + 1012 /*Model2056.gear*/), pp_ld_s16((m + 1014 /*Model2056.commandgear*/)));
            }
        else
            {
                if (((((s32)(pp_ld_s16((m + 1012 /*Model2056.gear*/)))) == 0) || (((s32)(pp_ld_s16((m + 1012 /*Model2056.gear*/)))) == (-1))))
                    pp_call_v(0x800E313Cu, "iff", "func_800E313C", 3, pp_ai((u32)(m)), pp_af(modupshiftangvel), pp_af(moddownshiftangvel));
                if ((pp_ld_f32((m + 1032 /*Model2056.engangvel*/)) > modupshiftangvel))
                    pp_call_v(0x800E30F4u, "i", "func_800E30F4", 1, pp_ai((u32)(m)));
                if ((pp_ld_f32((m + 1032 /*Model2056.engangvel*/)) < moddownshiftangvel))
                    pp_call_v(0x800E30ACu, "i", "func_800E30AC", 1, pp_ai((u32)(m)));
            }
    }
}

PPRet pp_thunk_func_800E31D4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E31D4((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E31D4 = { "func_800E31D4", 0x800E31D4u, "i", 'v', 32, pp_thunk_func_800E31D4, 'g' };
