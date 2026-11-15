/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BC21C
 *   ROM addr : 0x800BC21C   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BC21C.c (byte-matched; lock src/blob/func_800BC21C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BC21C.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800BC21C(u32 vector);

/* func_800BC21C @ 0x800BC21C: mechanically ported by port.py */
f32 pp_func_800BC21C(u32 vector)
{
    {
        f32 value;
        f32 result;
        f32 z;
        (value = (f32)(pp_ld_f32((vector + (u32)(0) * 4u))));
        (result = (f32)(value));
        (z = (f32)(pp_ld_f32((vector + (u32)(2) * 4u))));
        if ((z > 0x0.0p+0f))
            {
                if ((z < 0x1.9000000000000p+8f))
                    (result = (f32)((value / z)));
                else
                    (result = (f32)((value * pp_ld_f32(0x80123E04u))));
            }
        else
            if ((z < 0x0.0p+0f))
                {
                    if ((z > (-0x1.9000000000000p+8f)))
                        (result = (f32)((((-value)) / z)));
                    else
                        (result = (f32)((value * pp_ld_f32(0x80123E08u))));
                }
        return result;
    }
}

PPRet pp_thunk_func_800BC21C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800BC21C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BC21C = { "func_800BC21C", 0x800BC21Cu, "i", 'f', 32, pp_thunk_func_800BC21C, 'g' };
