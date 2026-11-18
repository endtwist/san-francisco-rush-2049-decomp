/*
 * car_physics_pipeline — runs the physics steps for one car.
 *
 * Calls, in order: road, forces1, forces2, antispin, torques,
 * accelerations, velocities, positions.
 *
 * ROM: 0x800E2A64 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef car_physics_pipeline   /* rom_calls.h names the callers' macro; this file defines the function */

void car_physics_pipeline(Car *car);

void car_physics_pipeline(Car *car)
{
    /* the phases are still ports reached by address (pp_call); the car goes to them as the address the map gives it */
    u32 addr = nat_map_n64(car);

    road(addr);
    forces1(addr);
    forces2(addr);
    antispin(addr);
    torques(addr);
    accelerations(addr);
    velocities(addr);
    positions(addr);
}

PPRet pp_thunk_car_physics_pipeline(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_physics_pipeline((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_physics_pipeline = { "car_physics_pipeline", 0x800E2A64u, "i", 'v', 32, pp_thunk_car_physics_pipeline, 'g' };
