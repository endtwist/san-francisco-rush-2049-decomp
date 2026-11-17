/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_physics_pipeline
 *   ROM addr : 0x800E2A64   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/object_update_full.c (byte-matched; lock src/blob/object_update_full.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/car_physics_pipeline.c (see docs/058). */
#include "pp_rt.h"

void pp_car_physics_pipeline(u32 arg0);

/* car_physics_pipeline @ 0x800E2A64: mechanically ported by port.py */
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
