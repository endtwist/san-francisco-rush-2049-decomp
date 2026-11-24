/*
 * car_reckon_snapshot -- copies a car's state into its dead-reckoning copy.
 *
 * Copies the orientation (UV) to reckon_UV, computes the scaled speed (mph_758_) as the mean of the two rear wheels' radius * angular velocity times a
 * constant, copies the four suspension compressions (suscomp) to wheelHeight_* and the four wheel gaps (wheel_gap) to airdist, and the
 * base vectors base_RWA, base_RWV and base_RWR to reckon_RWV, reckon_RWA and reckonRWR.
 *
 * ROM: 0x800D4DFC
 */
#include "native/types.h"

/* the orientation and its reckoned copy are nine consecutive floats each */
_Static_assert(offsetof(Car, UV_22) - offsetof(Car, UV_00) == 8 * sizeof(f32), "Car.UV is one 3x3 matrix");
_Static_assert(offsetof(Car, reckon_UV_22) - offsetof(Car, reckon_UV_00) == 8 * sizeof(f32), "Car.reckon_UV is one 3x3 matrix");

void car_reckon_snapshot(Car *object);
void mat3_copy(const f32 *src, f32 *dst);

void car_reckon_snapshot(Car *object)
{
    mat3_copy(&object->UV_00, &object->reckon_UV_00);
    object->mph_758_ = (s16)pp_f2i_s32(((object->tire3_tradius * object->tire3_angvel + object->tire2_angvel * object->tire2_tradius) * 0.5f) * 2.7272727f);
    object->wheelHeight_vj_wheelHeight = object->suscomp_0;
    object->wheelHeight_1 = object->suscomp_1;
    object->wheelHeight_2 = object->suscomp_2;
    object->wheelHeight_3 = object->suscomp_3;
    for (s32 i = 0; i < 4; i++)
        object->airdist[i] = object->wheel_gap[i];
    object->reckon_RWV_x = object->base_RWA_x;
    object->reckon_RWV_y = object->base_RWA_y;
    object->reckon_RWV_z = object->base_RWA_z;
    object->reckon_RWA_x = object->base_RWV_x;
    object->reckon_RWA_y = object->base_RWV_y;
    object->reckon_RWA_z = object->base_RWV_z;
    object->reckonRWR[0] = object->base_RWR_x;
    object->reckonRWR[1] = object->base_RWR_y;
    object->reckonRWR[2] = object->base_RWR_z;
}
