/*
 * phys_phase_g — pipeline phase G: velocity update, speed cap and rest damping.
 *
 * Local velocity (Car.V) += acceleration (Car.A) * dt. With
 * throttle below a constant the tiny x and z components are zeroed. Speed magvel
 * is the length of the velocity unless the car's player record is excluded with state 2. Over 300 the
 * velocity is scaled back to 300 and the phase ends. Otherwise the angular
 * velocity (Car.W) gains angular acceleration * dt, minus damping by phys_angvel_damping when
 * forceavg (body force length) is nonzero; with all four
 * wheel heights above 0 or the car enabled flag set it is also reduced by |w|^2 times a drag
 * constant (phys_angdrag_enabled or phys_angdrag_airborne). At speed under 3 the car is stopped when
 * the pedal (brake_3D4) exceeds 0.5 or the up y (UV_11) is negative, and the spin
 * is zeroed when upside down (up y < -0.75) and slow.
 *
 * ROM: 0x800E114C (948 bytes)
 */
#include <math.h>
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "physics/physai.h"

void phys_phase_g(Car *car);

#define RUN(first, last, n) (offsetof(Car, last) == offsetof(Car, first) + sizeof(f32) * ((n) - 1))
_Static_assert(RUN(A_x_28, A_z_30, 3), "A is not three consecutive floats");
_Static_assert(RUN(AA_x, AA_z, 3), "AA is not three consecutive floats");
_Static_assert(RUN(V_x_40, V_z_48, 3), "V is not three consecutive floats");
_Static_assert(RUN(W_x, W_z, 3), "W is not three consecutive floats");

/* phys_phase_g @ 0x800E114C */
void phys_phase_g(Car *car)
{
    f32 d[3];
    f32 *const v = &car->V_x_40;
    f32 *const w = &car->W_x;
    const f32 *const accel = &car->A_x_28;
    const f32 *const angaccel = &car->AA_x;
    const f32 *const gap = car->wheel_gap;
    f32 speed;
    s32 i;

    for (i = 0; i < 3; i++)
        d[i] = accel[i] * car->dt_634_;
    for (i = 0; i < 3; i++)
        v[i] = d[i] + v[i];
    if (car->throttle < phys_vel_zero_throttle) {
        f32 eps = phys_vel_zero_eps;

        if (fabsf(v[0]) < eps)
            v[0] = 0.0f;
        if (fabsf(v[2]) < eps)
            v[2] = 0.0f;
    }
    if (game_car[NAT_IDX(car->slot_7C6, 6)].pl_excluded != 2)
        car->magvel_3F0 = phys_ground_speed(v);
    speed = car->magvel_3F0;
    if (speed > 300.0f) {
        f32 k = 300.0f / speed;

        for (i = 0; i < 3; i++)
            v[i] = v[i] * k;
        return;
    }
    for (i = 0; i < 3; i++)
        d[i] = angaccel[i] * car->dt_634_;
    if (car->forceavg != 0.0f) {
        f32 k = phys_angvel_damping;

        for (i = 0; i < 3; i++)
            d[i] = d[i] - w[i] * k;
    }
    for (i = 0; i < 3; i++)
        w[i] = d[i] + w[i];
    if ((gap[0] > 0.0f && gap[1] > 0.0f && gap[2] > 0.0f && gap[3] > 0.0f) || car->enabled) {
        f32 m = phys_ground_speed(w);
        f32 k = m * m * (car->enabled ? phys_angdrag_enabled : phys_angdrag_airborne);

        for (i = 0; i < 3; i++) {
            f32 x = w[i];

            w[i] = x - x * k;
        }
    }
    if (car->magvel_3F0 < 3.0f && (car->brake_3D4 > 0.5f || car->UV_11_2FC < 0.0f)) {
        v[0] = 0.0f;
        v[2] = 0.0f;
    }
    if (car->magvel_3F0 < 3.0f && car->UV_11_2FC < -0.75f && phys_ground_speed(w) < 0.5f) {
        w[0] = 0.0f;
        w[1] = 0.0f;
        w[2] = 0.0f;
    }
}

PPRet pp_thunk_phys_phase_g(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    phys_phase_g((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_phys_phase_g = { "velocities", 0x800E114Cu, "i", 'v', 32, pp_thunk_phys_phase_g, 'h' };
