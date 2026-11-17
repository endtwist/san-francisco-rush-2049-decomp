/*
 * scene_node_world_pos — sums a scene node's position with its ancestors'.
 *
 * Writes into the vec3 `arg0` the position of scene node `arg1`: the sum of
 * the positions (transform record +36..+44) of the node and of each ancestor,
 * found one at a time with scene_parent_find until it returns -1.
 *
 * ROM: 0x800ABBD0 (248 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_world_pos(u32 arg0, s32 arg1);

void pp_scene_node_world_pos(u32 arg0, s32 arg1)
{
    {
        u32 out = arg0;
        u32 e = 0x8012E700u;
        s32 idx;
        pp_st_f32(out + 0 * 4u, pp_ld_f32(pp_ld_u32(e + (u32)arg1 * 68u + 8 /*.obj*/) + 36 * 1u));
        pp_st_f32(out + 1 * 4u, pp_ld_f32(pp_ld_u32(e + (u32)arg1 * 68u + 8 /*.obj*/) + 40 * 1u));
        pp_st_f32(out + 2 * 4u, pp_ld_f32(pp_ld_u32(e + (u32)arg1 * 68u + 8 /*.obj*/) + 44 * 1u));
        idx = (s16)pp_call_i(0x800A7BF8u, "i", "scene_parent_find", 1, pp_ai((u32)(s16)arg1));
        while (idx != -1)
            {
                pp_st_f32(out + 0 * 4u, pp_ld_f32(out + 0 * 4u) + pp_ld_f32(pp_ld_u32(e + (u32)idx * 68u + 8 /*.obj*/) + 36 * 1u));
                pp_st_f32(out + 1 * 4u, pp_ld_f32(out + 1 * 4u) + pp_ld_f32(pp_ld_u32(e + (u32)idx * 68u + 8 /*.obj*/) + 40 * 1u));
                pp_st_f32(out + 2 * 4u, pp_ld_f32(out + 2 * 4u) + pp_ld_f32(pp_ld_u32(e + (u32)idx * 68u + 8 /*.obj*/) + 44 * 1u));
                idx = (s16)pp_call_i(0x800A7BF8u, "i", "scene_parent_find", 1, pp_ai((u32)(s16)idx));
            }
    }
}

PPRet pp_thunk_scene_node_world_pos(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_world_pos(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_world_pos = { "scene_node_world_pos", 0x800ABBD0u, "ii", 'v', 32, pp_thunk_scene_node_world_pos, 'g' };
