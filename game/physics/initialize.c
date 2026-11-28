/*
 * initialize -- resets a car's dynamic state for a new run.
 *
 * Takes the car. Zeroes velocities, forces and several scalar fields, sets the initial dt and thump threshold, builds the identity orientation (when
 * cheat_super_speed is set the diagonal is scaled by super_speed_uv_diag), then calls carsetup, init_road and init_collision. Finally it resets fields
 * of the car's game record (game_car[slot]: pl_health is set to 800, the others to 0).
 *
 * The six 3-vectors that are zeroed are 18 consecutive floats (checked below).
 *
 * ROM: 0x800D1004
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/array_bounds.h"

_Static_assert(offsetof(Car, W_z) - offsetof(Car, F_x) == 17 * sizeof(f32), "Car.F .. W is not 18 consecutive floats");
_Static_assert(offsetof(Car, UV_22) - offsetof(Car, UV_00) == 8 * sizeof(f32), "Car.UV is one 3x3 matrix");

void initialize(Car *car);
void mat3_copy(const f32 *src, f32 *dst);
void carsetup(Car *m);
void init_road(Car *m);
void init_collision(Car *p);

/* the identity matrix */
static const f32 identity_matrix[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

void initialize(Car *car)
{
    f32 *const vectors = &car->F_x;
    f32 *const uv = &car->UV_00;
    CarData *rec = &ARRAY_AT(game_car, car->slot);
    s32 i;

    car->pitchangle = 0.0f;
    car->torque_1 = 0.0f;
    car->torque_0 = 0.0f;
    car->torque_2 = 5.0e1f;
    car->torque_3 = 5.0e1f;
    car->dt = car_init_dt;
    car->brakeroll = 3.0f;
    car->shifttime = 0.0f;
    car->thumpthreshold = car_init_thumpthreshold;
    car->thumpflag = 0;
    for (i = 0; i < 18; i++)
        vectors[ARRAY_IDX(i, 18)] = 0.0f;
    car->engangvel = 0.0f;
    mat3_copy(identity_matrix, uv);
    if (cheat_super_speed.super_speed) {
        f32 diagonal = super_speed_uv_diag;

        uv[0] = diagonal;
        uv[4] = diagonal;
        uv[8] = diagonal;
    }
    carsetup(car);
    init_road(car);
    init_collision(car);
    car->enabled = 0;
    rec->pl_health = 800;
    rec->pl_fire_flash = 0;
    rec->pl_armour_state = 0;
    rec->pl_flags = 0;
    rec->pl_aim_pitch = 0.0f;
    rec->pl_aim_yaw = 0.0f;
    rec->clear = 0;
    car->forceavg = 0.0f;
    car->bog_state = 3;
}
