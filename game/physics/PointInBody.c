/*
 * PointInBody — tests whether a point lies inside a car's body box.
 *
 * Returns 1 when the point's x is between the body limits at +244 and +280,
 * its z between those at +252 and +288, and its y between -1 and the third
 * argument; otherwise 0.
 *
 * ROM: 0x800CEC8C (176 bytes)
 */
#include "native/types.h"

s32 PointInBody(const Car *car, const f32 point[3], f32 ymax);

s32 PointInBody(const Car *car, const f32 point[3], f32 ymax)
{
    f32 x = point[0];
    f32 y = point[1];
    f32 z = point[2];

    if (car->BODYR_0_x < x || x < car->BODYR_3_x)
        return 0;
    if (ymax < y || y < -1.0f)
        return 0;
    if (car->BODYR_0_z < z || z < car->BODYR_3_z)
        return 0;
    return 1;
}
