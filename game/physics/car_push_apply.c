/*
 * car_push_apply — shoves a car along a direction.
 *
 * The magnitude is one constant when the car's flag at +0x640 is 0 and
 * another otherwise. The direction is normalised and scaled by it (a
 * fixed vector along x when its squared length is below a constant),
 * rotated into the car's frame with the basis at +0x7A0 and added to the
 * car's force at +0x124.
 *
 * ROM: 0x800FD8DC (284 bytes)
 *
 * dc-direct: 0x800A61B0=math/mat3_mul_vec3.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef car_push_apply       /* rom_calls.h: the registry call of this function */
#undef mat3_mul_vec3        /* the converted function, called directly */

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void car_push_apply(Car *car, const f32 *dir);

/* adds the push along `dir` (a vector, not necessarily a unit one) to the car's force, in the car's frame */
void car_push_apply(Car *car, const f32 *dir)
{
    f32 push[3];
    f32 frame_push[3];
    f32 mag = car->enabled == 0 ? k_car_push.magnitude_normal : k_car_push.magnitude_crashed;
    f32 len = (dir[0] * dir[0] + dir[1] * dir[1]) + dir[2] * dir[2];
    s32 i;

    if (len < k_car_push.min_len2) {
        push[0] = mag;
        push[1] = 0.0f;
        push[2] = 0.0f;
    } else {
        len = mag / sqrtf(len);
        for (i = 0; i < 3; i++)
            push[i] = dir[i] * len;
    }
    mat3_mul_vec3(push, frame_push, &car->reckon_UV_00);
    car->CENTERFORCE_x = car->CENTERFORCE_x + frame_push[0];
    car->CENTERFORCE_y = car->CENTERFORCE_y + frame_push[1];
    car->CENTERFORCE_z = car->CENTERFORCE_z + frame_push[2];
}

PPRet pp_thunk_car_push_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 dir[3] = { nt_rdf(a[1].v.i), nt_rdf(a[1].v.i + 4), nt_rdf(a[1].v.i + 8) };
    car_push_apply((Car *)nat_ptr(a[0].v.i), dir);
    return r;
}
const PPPortInfo pp_info_car_push_apply = { "car_push_apply", 0x800FD8DCu, "ii", 'v', 32, pp_thunk_car_push_apply, 'g' };
