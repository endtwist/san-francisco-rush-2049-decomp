/*
 * scene_node_pose_set — sets a scene node's position and orientation.
 *
 * Sets the pose of scene node `arg0`. A non-null `arg1` is a vec3 copied to the
 * position slot (+36..+44) of the node's transform record; a non-null `arg2` is
 * a 3x3 matrix copied into the record by 0x8008D6B0.
 *
 * ROM: 0x8008D6FC (104 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_pose_set(s16 arg0, u32 arg1, u32 arg2);

void pp_scene_node_pose_set(s16 arg0, u32 arg1, u32 arg2)
{
    {
        u32 new_var2;
        u32 temp_a3;
        u32 new_var;
        new_var = 0x8012E708u;
        new_var2 = new_var + (u32)(arg0 * 68) * 1u;
        temp_a3 = (u32)pp_ld_s32(new_var2);
        new_var = temp_a3 + 40 * 1u;
        if (arg1 != 0)
            {
                pp_st_f32(temp_a3 + 36 * 1u, pp_ld_f32(arg1 + 0 * 1u));
                pp_st_f32(new_var, pp_ld_f32(arg1 + 4 * 1u));
                pp_st_f32(temp_a3 + 44 * 1u, pp_ld_f32(arg1 + 8 * 1u));
            }
        if (arg2 != 0)
            {
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(arg2), pp_ai(temp_a3));
            }
    }
}

PPRet pp_thunk_scene_node_pose_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_pose_set((s16)a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_pose_set = { "scene_node_pose_set", 0x8008D6FCu, "iii", 'v', 32, pp_thunk_scene_node_pose_set, 'g' };
