/*
 * syminit -- initialises the physics state of a car.
 *
 * Calls initialize on the body, sets the input fields to neutral (steer, clutch and brake 0, throttle (gas) 1.0, gear 1), then runs road and positions
 * and sets the rpm from the engine angular velocity scaled by two constants.
 *
 * ROM: 0x800D11BC
 */
#include "native/types.h"

void initialize(Car *car);
void positions(Car *m);
void pp_syminit(Car *car);
void road(Car *car);

void pp_syminit(Car *car)
{
    initialize(car);
    car->steer = 0.0f;
    car->mainin_clutch = 0.0f;
    car->mainin_brake = 0.0f;
    car->gas = 1.0f;
    car->mainin_gear = 1;
    road(car);
    positions(car);
    car->rpm = (s16)pp_f2i_s32((car->engangvel * rdpstorpm) * rpm_display_scale);
}
