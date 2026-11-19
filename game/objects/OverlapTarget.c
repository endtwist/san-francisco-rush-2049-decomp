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
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"

s32 pp_OverlapTarget(const s16 *slotp, const f32 *pos, const f32 *radiusp, f32 *dist);

/* OverlapTarget @ 0x8010C448 */
s32 pp_OverlapTarget(const s16 *slotp, const f32 *pos, const f32 *radiusp, f32 *dist)
{
    s16 slot = *slotp;
    f32 radius = *radiusp;
    const CarData *gc;
    f32 delta[3];
    f32 dsq;
    f32 gap;

    if (NAT_AT(cars, slot).done_a == 0)
        return 0;
    gc = &NAT_AT(game_car, slot);
    delta[0] = gc->pos[0] - pos[0];
    delta[1] = gc->pos[1] - pos[1];
    delta[2] = gc->pos[2] - pos[2];
    dsq = delta[0] * delta[0] + delta[2] * delta[2];
    radius = radius + 3.5f;
    gap = dsq - radius * radius;
    if (dist)
        *dist = gap;
    if (gap > 0.0f)
        return 0;
    if (delta[1] > -2.0f && delta[1] < 18.0f)
        return 1;
    return 0;
}

PPRet pp_thunk_OverlapTarget(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s16 slot = (s16)nt_rd16(a[0].v.i);
    f32 pos[3] = { nt_rdf(a[1].v.i), nt_rdf(a[1].v.i + 4), nt_rdf(a[1].v.i + 8) };
    f32 radius = nt_rdf(a[2].v.i);
    f32 gap = 0.0f;
    r.i = (u32)pp_OverlapTarget(&slot, pos, &radius, a[3].v.i ? &gap : NULL);
    if (a[3].v.i)
        nt_wrf(a[3].v.i, gap);
    return r;
}
const PPPortInfo pp_info_OverlapTarget = { "OverlapTarget", 0x8010C448u, "iiii", 'i', 32, pp_thunk_OverlapTarget, 'g' };
