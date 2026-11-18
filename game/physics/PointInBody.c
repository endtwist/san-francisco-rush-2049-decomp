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
#include "native/types.h"
#include "native/nat.h"

s32 PointInBody(const Car *car, const f32 point[3], f32 ymax);

s32 PointInBody(const Car *car, const f32 point[3], f32 ymax)
{
    f32 x = point[0];
    f32 y = point[1];
    f32 z = point[2];

    if (car->BODYR_0_x < x || x < car->BODYR_3_x_118)
        return 0;
    if (ymax < y || y < -1.0f)
        return 0;
    if (car->BODYR_0_z < z || z < car->BODYR_3_z_120)
        return 0;
    return 1;
}

PPRet pp_thunk_PointInBody(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the point is three consecutive words of the caller (frame or record): read them one by one */
    f32 point[3];
    point[0] = *(const f32 *)nat_ptr(a[1].v.i + 0);
    point[1] = *(const f32 *)nat_ptr(a[1].v.i + 4);
    point[2] = *(const f32 *)nat_ptr(a[1].v.i + 8);
    r.i = (u32)PointInBody((const Car *)nat_ptr(a[0].v.i), point, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_PointInBody = { "PointInBody", 0x800CEC8Cu, "iif", 'i', 32, pp_thunk_PointInBody, 'g' };
