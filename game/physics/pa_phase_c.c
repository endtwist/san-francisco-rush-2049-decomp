/*
 * phys_phase_c — pipeline phase C: total body force.
 *
 * If the no-thrust flag (Car.nothrusttorque) is set and the mean of the two rear tire forces'
 * z is positive, each rear wheel's z is blended toward it (zeroed when that wheel's
 * road code is 8). The force Car.F is then the sum of the four tire forces plus
 * gravity, drag (Car.D) and the summed body forces (whose length goes to
 * Car.forceavg) and the centre force. Gravity is mass_scale times force_scale
 * down the world y axis, scaled through a per-car table when state_3F8
 * is nonzero and the car is moving in -x, then taken into the car's frame
 * (Car.UV) as Car.G.
 *
 * ROM: 0x800E1C30 (848 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "physics/physai.h"
#include "rom_calls.h"
#undef mat3_mul_vec3

void phys_phase_c(Car *car);
#define RUN(first, last, n) (offsetof(Car, last) == offsetof(Car, first) + sizeof(f32) * ((n) - 1))
_Static_assert(RUN(TIREFORCE_0_x, TIREFORCE_3_z_90, 12), "the tire forces are not twelve consecutive floats");
_Static_assert(RUN(BODYFORCE_0_x, BODYFORCE_3_z_F0, 12), "the body forces are not twelve consecutive floats");
_Static_assert(RUN(F_x_10, F_z, 3), "F is not three consecutive floats");
_Static_assert(RUN(GRW_x, GRW_z, 3), "GRW is not three consecutive floats");
_Static_assert(RUN(G_x_208, G_z_210, 3), "G is not three consecutive floats");
_Static_assert(RUN(D_x_58, D_z_60, 3), "D is not three consecutive floats");
_Static_assert(RUN(CENTERFORCE_x, CENTERFORCE_z, 3), "the centre force is not three consecutive floats");
_Static_assert(RUN(UV_00_2EC, UV_22_30C, 9), "UV is not nine consecutive floats");

void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);

static void vadd_to(f32 *dst, const f32 *a)            /* dst = a + dst (ROM operand order) */
{
    s32 i;

    for (i = 0; i < 3; i++)
        dst[i] = a[i] + dst[i];
}

/* one rear wheel's z force: zeroed over a road code of 8, else blended toward t by the tuning's rear blend */
static void rear_blend(const Car *car, f32 *wz, s32 code, f32 t)
{
    if (code == 8) {
        *wz = 0.0f;
    } else {
        f32 b = car->params->rear_blend;

        *wz = *wz * b + t * (1.0f - b);
    }
}

/* phys_phase_c @ 0x800E1C30 */
void phys_phase_c(Car *car)
{
    f32 *const tf = &car->TIREFORCE_0_x;
    f32 *const f = &car->F_x_10;
    f32 *const bf = &car->BODYFORCE_0_x;
    f32 fp[3];                                  /* the summed body forces */
    s32 i;

    if (car->nothrusttorque != 0) {
        f32 t = (tf[8] + tf[11]) * 0.5f;        /* z of the rear tires 2 and 3 */

        if (t > 0.0f) {
            rear_blend(car, &tf[8], car->roadcode_3_618, t);
            rear_blend(car, &tf[11], car->roadcode_2_614, t);
        }
    }
    for (i = 0; i < 3; i++)
        f[i] = tf[i] + tf[3 + i];
    vadd_to(f, tf + 6);
    vadd_to(f, tf + 9);
    car->GRW_y = car->mass_scale * force_scale * -1.0f;
    if (car->state_3F8 != 0 && car->RWR[1] <= car->lastRWR_y) {
        s32 row = car->kind == 2 ? car->slot_7C6 + 1 : 0;
        s8 k = car_param_idx.v[NAT_IDX(row * 13 + car->car_type, 68)];

        car->GRW_y = car->GRW_y * NAT_AT(gravity_gear_scale, k);
    }
    (mat3_mul_vec3)(&car->GRW_x, &car->G_x_208, &car->UV_00_2EC);
    vadd_to(f, &car->G_x_208);
    vadd_to(f, &car->D_x_58);
    for (i = 0; i < 3; i++)
        fp[i] = bf[i] + bf[3 + i];
    vadd_to(fp, bf + 6);
    vadd_to(fp, bf + 9);
    car->forceavg = phys_ground_speed(fp);
    vadd_to(f, fp);
    vadd_to(f, &car->CENTERFORCE_x);
}

PPRet pp_thunk_phys_phase_c(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    phys_phase_c((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_phys_phase_c = { "forces2", 0x800E1C30u, "i", 'v', 32, pp_thunk_phys_phase_c, 'h' };
