/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_matrix_frame_scale
 *   ROM addr : 0x800E8CB8   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/View3Cam/group.c (byte-matched; lock src/blob/groups/View3Cam/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/car_matrix_frame_scale.c (see docs/058). */
#include "pp_rt.h"

void pp_car_matrix_frame_scale(u32 car, u32 vel, u32 mat);

/* car_matrix_frame_scale @ 0x800E8CB8: mechanically ported by port.py */
void pp_car_matrix_frame_scale(u32 car, u32 vel, u32 mat)
{
    PP_FRAME(_fp, 40);
    {
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(mat), pp_ai(_fp + 0));
        if (pp_ld_s8(0x801613ABu) != 0)
            {
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(0x801106C0u + (u32)pp_ld_s8(0x801613ABu) * 4u));
                pp_st_f32(_fp + 0 + 4 * 4u, pp_ld_f32(_fp + 0 + 4 * 4u) * pp_ld_f32(0x801106C0u + (u32)pp_ld_s8(0x801613ABu) * 4u));
                pp_st_f32(_fp + 0 + 7 * 4u, pp_ld_f32(_fp + 0 + 7 * 4u) * pp_ld_f32(0x801106C0u + (u32)pp_ld_s8(0x801613ABu) * 4u));
            }
        if (pp_ld_s32(car + 244 * 1u) >= 0)
            {
                pp_call_v(0x8008D6FCu, "iii", "scene_node_pose_set", 3, pp_ai((u32)(s16)pp_ld_s32(car + 244 * 1u)), pp_ai(vel), pp_ai(_fp + 0));
            }
    }
}

PPRet pp_thunk_car_matrix_frame_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_matrix_frame_scale(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_matrix_frame_scale = { "car_matrix_frame_scale", 0x800E8CB8u, "iii", 'v', 32, pp_thunk_car_matrix_frame_scale, 'g' };
