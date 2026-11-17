/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : transmission_shift
 *   ROM addr : 0x800ABBD0   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/transmission_shift.c (byte-matched; lock src/blob/transmission_shift.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_node_world_pos.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_node_world_pos(u32 arg0, s32 arg1);

/* transmission_shift @ 0x800ABBD0: mechanically ported by port.py */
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
