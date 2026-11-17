/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : tire_slip_factor_get
 *   ROM addr : 0x800D0AA0   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_800D0AA0.c (byte-matched; lock src/blob/func_800D0AA0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/tire_slip_factor_get.c (see docs/058). */
#include "pp_rt.h"

f32 pp_tire_slip_factor_get(u32 arg0);

/* tire_slip_factor_get @ 0x800D0AA0: mechanically ported by port.py */
f32 pp_tire_slip_factor_get(u32 arg0)
{
    {
        s8 temp_v0;
        temp_v0 = pp_ld_s8(arg0 + 13 * 1u);
        if (temp_v0 == 4)
            {
                return 0.75f;
            }
        if (temp_v0 == 3)
            {
                return 0.5f;
            }
        if (temp_v0 == 1)
            {
                return -0.25f;
            }
        if (temp_v0 == 2)
            {
                return -0.5f;
            }
        return 0.0f;
    }
}

PPRet pp_thunk_tire_slip_factor_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_tire_slip_factor_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_tire_slip_factor_get = { "tire_slip_factor_get", 0x800D0AA0u, "i", 'f', 32, pp_thunk_tire_slip_factor_get, 'g' };
