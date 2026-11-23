/*
 * car_reckon_snapshot — copies a car's state into its dead-reckoning copy.
 *
 * Copies the orientation (+748) to +1952, computes the scaled speed at
 * +1880 as the mean of the two rear wheels' radius * angular velocity
 * times a constant, copies the four suspension compressions (+1484) to
 * +1884 and the four air distances (+1516) to +1900, and the three base
 * vectors (+1844) to +1916.
 *
 * Native: the object is a Car; every field is a member (the reckoned suspension, air distances and vectors have the trace's names:
 * wheelHeight_vj_wheelHeight .. unk_768, airdist_76C, reckon_RWV_x .. reckonRWR). mat3_copy is the native callee (a direct call; under the
 * harness its registry call is replayed and its effect applied).
 *
 * ROM: 0x800D4DFC (248 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef car_reckon_snapshot   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_stage.h"
#include "native/nat_thunk.h"
#include "native/types.h"
#include "native/nat.h"

/* the orientation and its reckoned copy are nine consecutive floats each */
_Static_assert(offsetof(Car, UV_22) - offsetof(Car, UV_00) == 8 * sizeof(f32), "Car.UV is one 3x3 matrix");
_Static_assert(offsetof(Car, reckon_UV_22) - offsetof(Car, reckon_UV_00) == 8 * sizeof(f32), "Car.reckon_UV is one 3x3 matrix");

void car_reckon_snapshot(Car *object);
void (mat3_copy)(const f32 *src, f32 *dst);

/* car_reckon_snapshot @ 0x800D4DFC */
void car_reckon_snapshot(Car *object)
{
    (mat3_copy)(&object->UV_00, &object->reckon_UV_00);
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

PPRet pp_thunk_car_reckon_snapshot(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_reckon_snapshot((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_reckon_snapshot = { "car_reckon_snapshot", 0x800D4DFCu, "i", 'v', 32, pp_thunk_car_reckon_snapshot, 'g' };
