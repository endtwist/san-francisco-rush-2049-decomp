/*
 * target_overlap_low — tests whether a car overlaps a circular target, low version.
 *
 * Same test as OverlapTarget but the car's height relative to the target must
 * be between -2 and 4 instead of -2 and 18. Returns 0 if the slot is not
 * collidable; stores distance squared minus (radius + 3.5) squared into *dist
 * when dist is non-null.
 *
 * ROM: 0x8010C588 (320 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

s32 pp_target_overlap_low(const s16 *slotp, const f32 *pos, const f32 *radiusp, f32 *dist);

/* target_overlap_low @ 0x8010C588 */
s32 pp_target_overlap_low(const s16 *slotp, const f32 *pos, const f32 *radiusp, f32 *dist)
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
    if (delta[1] > -2.0f && delta[1] < 4.0f)
        return 1;
    return 0;
}
