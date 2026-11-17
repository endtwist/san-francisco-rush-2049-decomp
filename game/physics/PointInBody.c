/*
 * PointInBody — tests whether a point lies inside a car's body box.
 *
 * Returns 1 when the point's x is between the body limits at +244 and +280,
 * its z between those at +252 and +288, and its y between -1 and the third
 * argument; otherwise 0.
 *
 * ROM: 0x800CEC8C (176 bytes)
 */
#include "pp_rt.h"

s32 pp_PointInBody(u32 arg0, u32 arg1, f32 arg2);


s32 pp_PointInBody(u32 arg0, u32 arg1, f32 arg2)
{
    {
        f32 temp_f0;
        f32 temp_f0_2;
        f32 temp_f0_3;
        temp_f0 = pp_ld_f32(arg1 + 0 * 1u);
        if (pp_ld_f32(arg0 + 244 * 1u) < temp_f0 || temp_f0 < pp_ld_f32(arg0 + 280 * 1u))
            {
                return 0;
            }
        temp_f0_2 = pp_ld_f32(arg1 + 4 * 1u);
        if (arg2 < temp_f0_2 || temp_f0_2 < -1.0f)
            {
                return 0;
            }
        temp_f0_3 = pp_ld_f32(arg1 + 8 * 1u);
        if (pp_ld_f32(arg0 + 252 * 1u) < temp_f0_3 || temp_f0_3 < pp_ld_f32(arg0 + 288 * 1u))
            {
                return 0;
            }
        return 1;
    }
}

PPRet pp_thunk_PointInBody(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_PointInBody(a[0].v.i, a[1].v.i, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_PointInBody = { "PointInBody", 0x800CEC8Cu, "iif", 'i', 32, pp_thunk_PointInBody, 'g' };
