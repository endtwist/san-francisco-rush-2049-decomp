/*
 * phys_phase_f — pipeline phase F: linear and angular acceleration.
 *
 * Acceleration (A, three floats) = force sum (F) * (force_scale / mass); then calcaa turns the torque (M) into the angular acceleration
 * (AA) using per-axis factors of the car type.
 *
 * ROM: 0x800E1540 (96 bytes)
 * Native: takes the car; the force, acceleration, torque and angular acceleration vectors are runs of consecutive floats of the car (checked
 * below). calcaa is the native function, called directly.
 *
 * dc-direct: 0x800E1500=physics/calcaa.c
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef calcaa        /* the converted function, called directly */

_Static_assert(offsetof(Car, M_y_20) == offsetof(Car, M_x) + 4 && offsetof(Car, M_z) == offsetof(Car, M_x) + 8, "M is not three consecutive floats");
_Static_assert(offsetof(Car, AA_y_38) == offsetof(Car, AA_x) + 4 && offsetof(Car, AA_z) == offsetof(Car, AA_x) + 8, "AA is not three consecutive floats");

void calcaa(const Car *model, const f32 *moment, f32 *out);
void phys_phase_f(Car *car);

/* phys_phase_f @ 0x800E1540 */
void phys_phase_f(Car *car)
{
    f32 scale = force_scale / car->mass;

    car->A_x_28 = car->F_x_10 * scale;
    car->A_y = car->F_y * scale;
    car->A_z_30 = car->F_z * scale;
    calcaa(car, &car->M_x, &car->AA_x);
}

PPRet pp_thunk_phys_phase_f(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    phys_phase_f((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_phys_phase_f = { "accelerations", 0x800E1540u, "i", 'v', 32, pp_thunk_phys_phase_f, 'h' };
