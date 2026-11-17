/*
 * car_physics_pipeline — runs the physics steps for one car.
 *
 * Calls, in order: road, forces1, forces2, antispin, torques,
 * accelerations, velocities, positions.
 *
 * ROM: 0x800E2A64 (96 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_car_physics_pipeline(u32 arg0);


void pp_car_physics_pipeline(u32 arg0)
{
    {
        road(arg0);
        forces1(arg0);
        forces2(arg0);
        antispin(arg0);
        torques(arg0);
        accelerations(arg0);
        velocities(arg0);
        positions(arg0);
    }
}

PPRet pp_thunk_car_physics_pipeline(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_physics_pipeline(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_physics_pipeline = { "car_physics_pipeline", 0x800E2A64u, "i", 'v', 32, pp_thunk_car_physics_pipeline, 'g' };
