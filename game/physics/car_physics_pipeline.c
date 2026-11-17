/*
 * car_physics_pipeline — runs the physics steps for one car.
 *
 * Calls, in order: road, forces1, forces2, antispin, torques,
 * accelerations, velocities, positions.
 *
 * ROM: 0x800E2A64 (96 bytes)
 */
#include "pp_rt.h"

void pp_car_physics_pipeline(u32 arg0);


void pp_car_physics_pipeline(u32 arg0)
{
    {
        pp_call_v(0x800CF06Cu, "i", "road", 1, pp_ai(arg0));
        pp_call_v(0x800E23A4u, "i", "forces1", 1, pp_ai(arg0));
        pp_call_v(0x800E1C30u, "i", "forces2", 1, pp_ai(arg0));
        pp_call_v(0x800E1AA0u, "i", "antispin", 1, pp_ai(arg0));
        pp_call_v(0x800E15A0u, "i", "torques", 1, pp_ai(arg0));
        pp_call_v(0x800E1540u, "i", "accelerations", 1, pp_ai(arg0));
        pp_call_v(0x800E114Cu, "i", "velocities", 1, pp_ai(arg0));
        pp_call_v(0x800D0424u, "i", "positions", 1, pp_ai(arg0));
    }
}

PPRet pp_thunk_car_physics_pipeline(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_physics_pipeline(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_physics_pipeline = { "car_physics_pipeline", 0x800E2A64u, "i", 'v', 32, pp_thunk_car_physics_pipeline, 'g' };
