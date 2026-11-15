/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_gear_shift
 *   ROM addr : 0x800A7C9C   size: 208 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/car_gear_shift.c (byte-matched; lock src/blob/car_gear_shift.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_gear_shift.c (see docs/058). */
#include "pp_rt.h"

s16 pp_car_gear_shift(u32 a);

/* car_gear_shift @ 0x800A7C9C: mechanically ported by port.py */
s16 pp_car_gear_shift(u32 a)
{
    {
        s32 i;
        u32 e = (u32)(0x8012E700u);
        for ((i = (s32)(0)); (i < pp_ld_s32(0x80156990u)); ((i++), ({ u32 _o = e; e += 68u; _o; })))
            {
                if ((((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(a)), pp_ai((u32)(((u32)(((u32)(pp_ld_u32(((0x801161F4u + (u32)((((s32)(pp_ld_u16((e + 20 /*.key*/)))) >> 10)) * 8u) + 0 /*.base*/))) + (u32)((((((s32)(pp_ld_u16((e + 20 /*.key*/)))) & 1023)) * 88)) * 1u))))))) == 0))
                    {
                        return ((s16)(i));
                    }
            }
        return ((s16)((-1)));
    }
}

PPRet pp_thunk_car_gear_shift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_car_gear_shift((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_gear_shift = { "car_gear_shift", 0x800A7C9Cu, "i", 'i', 16, pp_thunk_car_gear_shift, 'g' };
