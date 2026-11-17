/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : autoshift
 *   ROM addr : 0x800E31D4   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E31D4.c (byte-matched; lock src/blob/func_800E31D4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/autoshift.c (see docs/058). */
#include "pp_rt.h"

void pp_autoshift(u32 m);

/* autoshift @ 0x800E31D4: mechanically ported by port.py */
void pp_autoshift(u32 m)
{
    {
        f32 modupshiftangvel;
        f32 moddownshiftangvel;
        f32 fact;
        fact = (pp_ld_f32(m + 976 /*Model2056.throttle*/) + (f32)3.0) * (f32)0.25;
        modupshiftangvel = (pp_ld_f32(pp_ld_u32(m + 4 /*Model2056.tuning*/) + 20 /*Tuning.shift_gain*/) * pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 172 /*Parameters.upshift*/)) * fact;
        moddownshiftangvel = (pp_ld_f32(pp_ld_u32(m + 4 /*Model2056.tuning*/) + 20 /*Tuning.shift_gain*/) * pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 176 /*Parameters.downshift*/)) * fact;
        if (pp_ld_s16(m + 1014 /*Model2056.commandgear*/) == 0 || pp_ld_s16(m + 1014 /*Model2056.commandgear*/) == -1)
            {
                pp_st_s16(m + 1012 /*Model2056.gear*/, pp_ld_s16(m + 1014 /*Model2056.commandgear*/));
            }
        else
            {
                if (pp_ld_s16(m + 1012 /*Model2056.gear*/) == 0 || pp_ld_s16(m + 1012 /*Model2056.gear*/) == -1)
                    pp_call_v(0x800E313Cu, "iff", "find_best_gear", 3, pp_ai(m), pp_af(modupshiftangvel), pp_af(moddownshiftangvel));
                if (pp_ld_f32(m + 1032 /*Model2056.engangvel*/) > modupshiftangvel)
                    pp_call_v(0x800E30F4u, "i", "upshift", 1, pp_ai(m));
                if (pp_ld_f32(m + 1032 /*Model2056.engangvel*/) < moddownshiftangvel)
                    pp_call_v(0x800E30ACu, "i", "downshift", 1, pp_ai(m));
            }
    }
}

PPRet pp_thunk_autoshift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_autoshift(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_autoshift = { "autoshift", 0x800E31D4u, "i", 'v', 32, pp_thunk_autoshift, 'g' };
