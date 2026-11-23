/*
 * initialize — resets a car's dynamic state for a new run.
 * Takes the car. Zeroes velocities, forces and several scalar fields, loads a
 * few constants from 0x80124160-0x80124168, builds the identity orientation at
 * car+748 (when the byte at 0x801427A1 is set the diagonal is scaled by the
 * constant at 0x80124168), then calls carsetup, init_road and init_collision.
 * Finally it resets fields of the car's race record (0x80152818 + slot*952: +902
 * is set to 800, the others to 0).
 *
 * Native: the car is a Car and its race record game_car[slot]; the six 3-vectors at +16 are 18 consecutive floats (checked below); the
 * identity matrix the orientation is copied from (the ROM table at 0x8011418C) is the constant array below. The callees (mat3_copy,
 * carsetup, init_road, init_collision) are the native functions, called directly in the end state; under the harness their registry calls
 * are replayed and their effects applied.
 *
 * ROM: 0x800D1004 (440 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef initialize   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"

_Static_assert(offsetof(Car, W_z) - offsetof(Car, F_x) == 17 * sizeof(f32), "Car.F .. W is not 18 consecutive floats");
_Static_assert(offsetof(Car, UV_22) - offsetof(Car, UV_00) == 8 * sizeof(f32), "Car.UV is one 3x3 matrix");

void initialize(Car *car);
void (mat3_copy)(const f32 *src, f32 *dst);
void (carsetup)(Car *m);
void (init_road)(Car *m);
void (init_collision)(Car *p);

/* the matrix at 0x8011418C: the identity */
static const f32 identity_matrix[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

/* initialize @ 0x800D1004 */
void initialize(Car *car)
{
    f32 *const vectors = &car->F_x;
    f32 *const uv = &car->UV_00;
    CarData *rec = &game_car[NAT_IDX(car->slot, 6)];
    s32 i;

    car->pitchangle = 0.0f;
    car->torque_1 = 0.0f;
    car->torque_0 = 0.0f;
    car->torque_2 = 5.0e1f;
    car->torque_3 = 5.0e1f;
    car->dt_634_ = car_init_dt;
    car->brakeroll = 3.0f;
    car->shifttime = 0.0f;
    car->thumpthreshold = car_init_thumpthreshold;
    car->thumpflag_642_ = 0;
    for (i = 0; i < 18; i++)
        vectors[NAT_IDX(i, 18)] = 0.0f;
    car->engangvel = 0.0f;
    (mat3_copy)(identity_matrix, uv);
    if (cheat_super_speed.super_speed) {
        f32 diagonal = super_speed_uv_diag;

        uv[0] = diagonal;
        uv[4] = diagonal;
        uv[8] = diagonal;
    }
    (carsetup)(car);
    (init_road)(car);
    (init_collision)(car);
    car->enabled = 0;
    rec->pl_health = 800;
    rec->pl_3a0 = 0;
    rec->pl_3a2 = 0;
    rec->pl_flags = 0;
    rec->pl_aim_pitch = 0.0f;
    rec->pl_aim_yaw = 0.0f;
    rec->clear = 0;
    car->forceavg = 0.0f;
    car->bog_state = 3;
}

PPRet pp_thunk_initialize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    initialize((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_initialize = { "initialize", 0x800D1004u, "i", 'v', 32, pp_thunk_initialize, 'g' };
