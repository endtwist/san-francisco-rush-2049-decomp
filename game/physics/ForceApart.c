/*
 * ForceApart — pushes the two cars of a collision pair apart.
 *
 * Takes the pair (a, b) and the contact direction; the car that is not the
 * `car` argument is the other one. The direction is normalised and scaled
 * by a constant (when its squared length is below a constant the push is
 * a fixed vector along x), rotated into each car's frame with the car's
 * basis (+0x7A0), and added to the force at +0x124 of `car` and subtracted
 * from that of the other car.
 *
 * ROM: 0x800CE1EC (364 bytes)
 *
 * dc-direct: 0x800A61B0=math/mat3_mul_vec3.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef ForceApart           /* rom_calls.h: the registry call of this function */
#undef mat3_mul_vec3        /* the converted function, called directly */

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void ForceApart(Car *car, Car *a, Car *b, const f32 *dir);

/* ForceApart @ 0x800CE1EC */
void ForceApart(Car *car, Car *a, Car *b, const f32 *dir)
{
    Car *other = car == a ? b : a;
    f32 push[3];
    f32 frame_push[3];
    f32 len = (dir[0] * dir[0] + dir[1] * dir[1]) + dir[2] * dir[2];
    s32 i;

    if (len < k_force_apart.min_len2) {
        push[0] = k_force_apart.fixed_x_push;
        push[1] = 0.0f;
        push[2] = 0.0f;
    } else {
        len = k_force_apart.scale / sqrtf(len);
        for (i = 0; i < 3; i++)
            push[i] = dir[i] * len;
    }
    mat3_mul_vec3(push, frame_push, &car->reckon_UV_00);
    car->CENTERFORCE_x = car->CENTERFORCE_x + frame_push[0];
    car->CENTERFORCE_y = car->CENTERFORCE_y + frame_push[1];
    car->CENTERFORCE_z = car->CENTERFORCE_z + frame_push[2];
    mat3_mul_vec3(push, frame_push, &other->reckon_UV_00);
    other->CENTERFORCE_x = other->CENTERFORCE_x - frame_push[0];
    other->CENTERFORCE_y = other->CENTERFORCE_y - frame_push[1];
    other->CENTERFORCE_z = other->CENTERFORCE_z - frame_push[2];
}

PPRet pp_thunk_ForceApart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 dir[3] = { nt_rdf(a[3].v.i), nt_rdf(a[3].v.i + 4), nt_rdf(a[3].v.i + 8) };
    ForceApart((Car *)nat_ptr(a[0].v.i), (Car *)nat_ptr(a[1].v.i), (Car *)nat_ptr(a[2].v.i), dir);
    return r;
}
const PPPortInfo pp_info_ForceApart = { "ForceApart", 0x800CE1ECu, "iiii", 'v', 32, pp_thunk_ForceApart, 'g' };
