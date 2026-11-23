/*
 * car_physics_pipeline — runs the physics steps for one car.
 *
 * Calls, in order: road, forces1, forces2, antispin, torques,
 * accelerations, velocities, positions.
 *
 * ROM: 0x800E2A64 (96 bytes)
 */
#include "native/types.h"

void car_physics_pipeline(Car *car);

/* the eight physics phases (physics/pa_phase_*.c, positions.c), each taking the car */
void road(Car *car);
void phys_phase_b(Car *car);
void phys_phase_c(Car *car);
void phys_phase_d(Car *car);
void phys_phase_e(Car *car);
void phys_phase_f(Car *car);
void phys_phase_g(Car *car);
void positions(Car *car);

void car_physics_pipeline(Car *car)
{
    road(car);
    phys_phase_b(car);
    phys_phase_c(car);
    phys_phase_d(car);
    phys_phase_e(car);
    phys_phase_f(car);
    phys_phase_g(car);
    positions(car);
}
