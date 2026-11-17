/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scene_node_pose_set
 *   ROM addr : 0x8008D6FC   size: 104 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008D6FC.c (byte-matched; lock src/blob/func_8008D6FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_node_pose_set.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_node_pose_set(s16 arg0, u32 arg1, u32 arg2);

/* scene_node_pose_set @ 0x8008D6FC: mechanically ported by port.py */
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
