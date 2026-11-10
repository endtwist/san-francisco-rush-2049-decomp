/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_physics_pipeline
 *   ROM addr : 0x800E2A64   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/object_update_full.c (byte-matched; lock src/blob/object_update_full.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_physics_pipeline.c (see docs/058). */
#include "pp_rt.h"

void pp_car_physics_pipeline(u32 arg0);

/* car_physics_pipeline @ 0x800E2A64: mechanically ported by port.py */
void pp_car_physics_pipeline(u32 arg0)
{
    {
        pp_call_v(0x800CF06Cu, "i", "func_800CF06C", 1, pp_ai((u32)(((u32)(arg0)))));
        pp_call_v(0x800E23A4u, "i", "func_800E23A4", 1, pp_ai((u32)(((u32)(arg0)))));
        pp_call_v(0x800E1C30u, "i", "func_800E1C30", 1, pp_ai((u32)(((u32)(arg0)))));
        pp_call_v(0x800E1AA0u, "i", "func_800E1AA0", 1, pp_ai((u32)(((u32)(arg0)))));
        pp_call_v(0x800E15A0u, "i", "func_800E15A0", 1, pp_ai((u32)(((u32)(arg0)))));
        pp_call_v(0x800E1540u, "i", "func_800E1540", 1, pp_ai((u32)(arg0)));
        pp_call_v(0x800E114Cu, "i", "func_800E114C", 1, pp_ai((u32)(((u32)(arg0)))));
        pp_call_v(0x800D0424u, "i", "func_800D0424", 1, pp_ai((u32)(((u32)(arg0)))));
    }
}

PPRet pp_thunk_car_physics_pipeline(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_physics_pipeline((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_physics_pipeline = { "car_physics_pipeline", 0x800E2A64u, "i", 'v', 32, pp_thunk_car_physics_pipeline, 'g' };
