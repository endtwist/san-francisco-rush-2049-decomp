/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : persp_divide_clamped
 *   ROM addr : 0x800BC21C   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BC21C.c (byte-matched; lock src/blob/func_800BC21C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/persp_divide_clamped.c (see docs/058). */
#include "pp_rt.h"

f32 pp_persp_divide_clamped(u32 vector);

/* persp_divide_clamped @ 0x800BC21C: mechanically ported by port.py */
f32 pp_persp_divide_clamped(u32 vector)
{
    {
        f32 value;
        f32 result;
        f32 z;
        value = pp_ld_f32(vector + 0 * 4u);
        result = value;
        z = pp_ld_f32(vector + 2 * 4u);
        if (z > 0.0f)
            {
                if (z < 4.0e2f)
                    result = value / z;
                else
                    result = value * pp_ld_f32(0x80123E04u);
            }
        else
            if (z < 0.0f)
                {
                    if (z > -4.0e2f)
                        result = -value / z;
                    else
                        result = value * pp_ld_f32(0x80123E08u);
                }
        return result;
    }
}

PPRet pp_thunk_persp_divide_clamped(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_persp_divide_clamped(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_persp_divide_clamped = { "persp_divide_clamped", 0x800BC21Cu, "i", 'f', 32, pp_thunk_persp_divide_clamped, 'g' };
