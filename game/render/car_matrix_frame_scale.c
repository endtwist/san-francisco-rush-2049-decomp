/*
 * car_matrix_frame_scale — poses a car's scene node from a matrix, with a y squash.
 *
 * Converts mat to a 3x3 (math_utility 0x8008D6B0). If the byte at 0x801613AB is
 * nonzero, the y components (elements 1, 4, 7) are multiplied by the entry of
 * the table at 0x801106C0 for that value. When the car has a scene node
 * (word at car+244 not negative) it sets the node's pose from position vel and
 * the matrix.
 *
 * ROM: 0x800E8CB8 (152 bytes)
 */
#include "pp_rt.h"

void pp_car_matrix_frame_scale(u32 car, u32 vel, u32 mat);

/* car_matrix_frame_scale @ 0x800E8CB8 */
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
