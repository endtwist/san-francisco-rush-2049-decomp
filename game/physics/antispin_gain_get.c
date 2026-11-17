/*
 * antispin_gain_get — gain of the yaw-assist (anti-spin) moment.
 *
 * Looks the gain up in the table at 0x801111E0 by two indices of the car
 * descriptor (s8 +13 as the row of 3 floats, s8 +11 as the column), then
 * adds one constant when the s8 from table 0x8011156C (indexed by the
 * descriptor's u8 +8) is 0 and subtracts another when it is 2. The result
 * is stored at car+0x5AC and read only by the yaw-assist phase.
 *
 * ROM: 0x800D0A34 (108 bytes)
 */
#include "pp_rt.h"

f32 pp_antispin_gain_get(u32 arg0);


f32 pp_antispin_gain_get(u32 arg0)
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

PPRet pp_thunk_antispin_gain_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_antispin_gain_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_antispin_gain_get = { "antispin_gain_get", 0x800D0A34u, "i", 'f', 32, pp_thunk_antispin_gain_get, 'g' };
