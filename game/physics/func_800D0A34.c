/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0A34
 *   ROM addr : 0x800D0A34   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_800D0A34.c (byte-matched; lock src/blob/func_800D0A34.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800D0A34.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800D0A34(u32 arg0);

/* func_800D0A34 @ 0x800D0A34: mechanically ported by port.py */
f32 pp_func_800D0A34(u32 arg0)
{
    {
        f32 var_f2;
        s8 temp_v0;
        var_f2 = pp_ld_f32(0x801111E0u + (u32)pp_ld_s8(arg0 + 13 * 1u) * 12u + (u32)pp_ld_s8(arg0 + 11 * 1u) * 4u);
        temp_v0 = pp_ld_s8(0x8011156Cu + pp_ld_u8(arg0 + 8 * 1u) * 1u);
        if (temp_v0 == 0)
            {
                var_f2 = var_f2 + pp_ld_f32(0x80124148u);
            }
        else
            if (temp_v0 == 2)
                {
                    var_f2 = var_f2 - pp_ld_f32(0x8012414Cu);
                }
        return var_f2;
    }
}

PPRet pp_thunk_func_800D0A34(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800D0A34(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0A34 = { "func_800D0A34", 0x800D0A34u, "i", 'f', 32, pp_thunk_func_800D0A34, 'g' };
