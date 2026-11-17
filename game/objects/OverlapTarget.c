/*
 * OverlapTarget — tests whether a car is inside a circular target.
 *
 * Takes a car slot (s16 at slotp), a position, a radius and an optional
 * distance output. Returns 0 at once if the slot's collidable flag (+2026 of
 * the 2056-byte record at 0x8014A250) is clear. Otherwise it measures the
 * horizontal (x, z) distance from the car's position to the target, adds 3.5
 * to the radius and stores distance squared minus radius squared into *dist
 * when dist is non-null. Returns 1 only when that gap is <= 0 and the car's
 * height relative to the target is between -2 and 18.
 *
 * ROM: 0x8010C448 (320 bytes)
 */
#include "pp_rt.h"

s32 pp_OverlapTarget(u32 slotp, u32 pos, u32 radiusp, u32 dist);

/* OverlapTarget @ 0x8010C448 */
s32 pp_OverlapTarget(u32 slotp, u32 pos, u32 radiusp, u32 dist)
{
    PP_FRAME(_fp, 24);
    {
        f32 dsq;
        f32 gap;
        s16 slot = pp_ld_s16(slotp);
        f32 radius = pp_ld_f32(radiusp);
        u32 gc;
        if (pp_ld_s8(0x8014A250u + (u32)slot * 2056u + 2026 /*ModelDat.collidable*/) == 0)
            {
                return 0;
            }
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(pos + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(pos + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(pos + 2 * 4u));
        gc = 0x80152818u;
        gc += (u32)(s32)slot * 952u;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(gc + 8 /*GameCar.RWR*/ + 0 * 4u) - pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(gc + 8 /*GameCar.RWR*/ + 1 * 4u) - pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(gc + 8 /*GameCar.RWR*/ + 2 * 4u) - pp_ld_f32(_fp + 12 + 2 * 4u));
        dsq = pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(_fp + 0 + 2 * 4u);
        radius = radius + 3.5f;
        gap = dsq - radius * radius;
        if (dist)
            {
                pp_st_f32(dist, gap);
            }
        if (gap > 0.0f)
            {
                return 0;
            }
        if (pp_ld_f32(_fp + 0 + 1 * 4u) > -2.0f && pp_ld_f32(_fp + 0 + 1 * 4u) < 18.0f)
            {
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_OverlapTarget(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_OverlapTarget(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_OverlapTarget = { "OverlapTarget", 0x8010C448u, "iiii", 'i', 32, pp_thunk_OverlapTarget, 'g' };
