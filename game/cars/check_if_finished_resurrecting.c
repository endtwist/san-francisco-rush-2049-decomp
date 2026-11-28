/*
 * check_if_finished_resurrecting -- completes a car's respawn once its flight has ended.
 *
 * Does nothing unless the car's respawn state is -2, the value update_resurrecting_car leaves when the flight is over. Then it sets it to -1, clears
 * `selected`, copies the respawn position into init_pos and the 3x3 orientation resurrect_uvs into inituv, and runs syminit on the car to reset its
 * physics state. The speed selects the start gear: 2 when it is at least 44, else 1, stored in mainin_gear, commandgear and gear. The velocity z of the
 * four tires is then set to the speed, the first one also in V_z, and each tire's angular velocity is that divided by the tire radius. Last,
 * `selected` of the car in the slot named by the car is set to 1.
 *
 * ROM: 0x800D1248
 */
#include "native/array_bounds.h"
#include "native/car_tire.h"

void pp_check_if_finished_resurrecting(Car *car);
void mat3_copy(const f32 *src, f32 *dst);
void pp_syminit(Car *car);

_Static_assert(offsetof(Car, TIREV_3_z) == offsetof(Car, TIREV_0_z) + 9 * sizeof(f32), "the tire velocities are not twelve consecutive floats");

void pp_check_if_finished_resurrecting(Car *car)
{
    s32 i;

    if (car->respawn != -2)
        return;
    car->selected = 0;
    car->respawn = -1;
    car->init_pos[0] = car->respawn_pos_x;
    car->init_pos[1] = car->respawn_pos_y;
    car->init_pos[2] = car->respawn_pos_z;
    mat3_copy(&car->resurrect_uvs_00, &car->inituv_0);
    pp_syminit(car);
    if ((f32)car->speed >= 44.0f) {
        car->mainin_gear = 2;
        car->commandgear = 2;
        car->gear = 2;
    } else {
        car->mainin_gear = 1;
        car->commandgear = 1;
        car->gear = 1;
    }
    car->V_z = (f32)car->speed;
    for (i = 0; i < 4; i++) {
        CarTireRef tire = car_tire_ref(car, i);
        f32 *vz = &car->TIREV_0_z + 3 * i;

        *vz = (f32)car->speed;
        *tire.angvel = *vz / *tire.tradius;
    }
    ARRAY_AT(cars, car->slot).selected = 1;
}
